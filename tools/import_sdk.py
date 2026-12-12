"""Find matching PsyQ inputs locally. Archive names never determine output paths."""
import hashlib
import io
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import tempfile
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
EXTRAS = Path("tools/psyq_lib/rtl42src/LIB")
# The largest required SDK file is under 2 MiB. Never unpack a whole SDK to disk.
LIMIT = 16 * 1024 * 1024


def sdk_files(root):
    required, optional = {}, {}
    for manifest, table in [("rev1", required), ("extra", optional)]:
        for line in (root / f"docs/{manifest}_build_inputs.sha256").read_text().splitlines():
            digest, name = line.split()
            path = Path(name)
            if path.parts[:2] not in (("tools", "psyq_real"), ("tools", "psyq_lib")):
                continue
            if path.name == "wibo":
                continue
            if ".." in path.parts or path.suffix.lower() not in (".exe", ".lib", ".zip"):
                raise ValueError(f"Invalid SDK destination {path}")
            table[path] = digest
    return required, optional


def check_destinations(root, paths):
    for path in paths:
        if any((root / part).is_symlink() for part in (path, *path.parents)):
            raise ValueError(f"Refusing SDK destination through a symlink: {path}")
    if (root / ".git").exists():
        tracked = subprocess.check_output(
            ["git", "ls-files", "--", "tools/psyq_real", "tools/psyq_lib"], cwd=root)
        if tracked:
            raise ValueError("SDK directories contain tracked files. Check git status.")
        ignored = subprocess.run(["git", "check-ignore", "--stdin"], cwd=root,
                                 input="".join(f"{p}\n" for p in paths),
                                 text=True, stdout=subprocess.PIPE, check=False)
        if set(ignored.stdout.splitlines()) != set(map(str, paths)):
            raise ValueError("SDK destinations must be ignored by Git. Check .gitignore.")


def inspect_bytes(data, wanted, found, depth=0):
    digest = hashlib.sha256(data).hexdigest()
    if digest in wanted:
        found[digest] = data
    elif depth < 2 and data.startswith(b"PK\x03\x04"):
        scan_zip(io.BytesIO(data), wanted, found, depth + 1)


def scan_zip(source, wanted, found, depth=0):
    with zipfile.ZipFile(source) as archive:
        for member in archive.infolist():
            if not member.is_dir() and member.file_size <= LIMIT:
                inspect_bytes(archive.read(member), wanted, found, depth)


def scan_tar(stream, wanted, found):
    with tarfile.open(fileobj=stream, mode="r|*") as archive:
        for member in archive:
            if member.isfile() and 0 < member.size <= LIMIT:
                with archive.extractfile(member) as entry:
                    inspect_bytes(entry.read(LIMIT + 1), wanted, found)


def scan_file(path, wanted, found):
    name = path.name.lower()
    # J421PD.ZIP is itself a verified input. Hash small archives before opening.
    if path.stat().st_size <= LIMIT:
        with path.open("rb") as f:
            data = f.read(LIMIT + 1)
        digest = hashlib.sha256(data).hexdigest()
        if digest in wanted:
            found[digest] = data
            return
    if name.endswith(".zip"):
        scan_zip(path, wanted, found)
    elif name.endswith((".tar", ".tar.gz", ".tgz", ".tar.xz", ".tar.bz2")):
        with path.open("rb") as f:
            scan_tar(f, wanted, found)
    elif name.endswith((".7z", ".rar", ".iso")):
        if not shutil.which("bsdtar"):
            raise ValueError("install bsdtar or unpack this archive first")
        # Repack as a stream. Do not extract paths, symlinks or devices to disk.
        with subprocess.Popen(["bsdtar", "-cf", "-", "--format=pax", "@" + str(path)],
                              stdin=subprocess.DEVNULL, stdout=subprocess.PIPE) as proc:
            with proc.stdout:
                scan_tar(proc.stdout, wanted, found)
            if proc.wait():
                raise ValueError("bsdtar could not read every entry")


def candidates(source):
    if source.is_file():
        yield source
    elif source.is_dir():
        for base, dirs, files in os.walk(source):
            dirs[:] = sorted(d for d in dirs if d != ".git")
            for name in sorted(files):
                path = Path(base, name)
                if not path.is_symlink() and path.is_file():
                    yield path
    else:
        print(f"No SDK input at {source}. Use make setup SDK=/path/to/your/sdk", file=sys.stderr)


def version(path):
    if EXTRAS in path.parents:
        return "4.2.1" if path.suffix == ".ZIP" else "4.2"
    return "4.7" if path.parent.name == "psyq_lib" else path.parent.name


def install(root, source):
    required, optional = sdk_files(root)
    targets = {**required, **optional}
    check_destinations(root, targets)
    found = {}
    missing = {}
    for path, digest in targets.items():
        dest = root / path
        if not dest.exists():
            missing[path] = digest
            continue
        if not dest.is_file() or dest.stat().st_size > LIMIT:
            raise ValueError(f"Move conflicting SDK input aside: {path}")
        data = dest.read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f"Wrong checksum for {path}. Move it aside and retry.")
        found[digest] = data  # Some 4.2 libraries are also used by the demo.

    wanted = set(missing.values())
    if not wanted.issubset(found):
        for path in candidates(source):
            try:
                scan_file(path, wanted, found)
            except (OSError, ValueError, RuntimeError, zipfile.BadZipFile, tarfile.TarError, zlib.error, EOFError) as exc:
                print(f"Skipping {path}: {exc}", file=sys.stderr)
            if wanted.issubset(found):
                break

    count = 0
    for path, digest in missing.items():
        if digest not in found:
            continue
        dest = root / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        # Publish the complete, verified file without replacing any existing entry.
        with tempfile.NamedTemporaryFile(dir=dest.parent) as tmp:
            tmp.write(found[digest])
            tmp.flush()
            os.link(tmp.name, dest)
        count += 1
    print(f"Installed {count} verified SDK files.")
    for label, table in [("Retail", required), ("Optional movie and demo", optional)]:
        absent = [p for p, h in table.items() if h not in found]
        print(f"{label}: {len(table) - len(absent)}/{len(table)} present")
        for path in absent:
            print(f"  Missing PsyQ {version(path)}  {path}  SHA-256 {table[path]}")
    return set(required.values()).issubset(found)


if __name__ == "__main__":
    try:
        if not install(ROOT, Path(sys.argv[1] or "sdk").expanduser()):
            sys.exit("Retail SDK incomplete. See docs/BUILD.md and rerun setup with more inputs.")
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit(f"SDK setup: {exc}")
