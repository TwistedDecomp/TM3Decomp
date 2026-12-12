"""Check the Git index, including force-added files, for local game and build inputs."""
import csv
import hashlib
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def private_hashes():
    with (ROOT / "docs/campaign_assets.csv").open(newline="") as f:
        hashes = {row["sha256"] for row in csv.DictReader(f)}
    for manifest in ("rev1", "extra"):
        for line in (ROOT / f"docs/{manifest}_build_inputs.sha256").read_text().splitlines():
            hashes.add(line.split()[0])
    return hashes


def audit(root):
    def listing(*args):
        return subprocess.check_output(["git", "ls-files", "-z", *args], cwd=root).split(b"\0")[:-1]

    ignored = set(listing("--cached", "--ignored", "--exclude-per-directory=.gitignore"))
    hashes = private_hashes()
    entries = listing("--stage")
    problems = []
    # Read staged blobs, even if the working copy has changed since git add.
    with subprocess.Popen(["git", "cat-file", "--batch"], cwd=root, stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as git:
        for entry in entries:
            meta, name = entry.split(b"\t", 1)
            mode, oid, stage = meta.split()
            path = name.decode(errors="replace")
            if name in ignored:
                problems.append(f"{path}: tracked despite .gitignore")
                continue
            if stage != b"0" or mode not in (b"100644", b"100755"):
                problems.append(f"{path}: unexpected Git entry")
                continue
            git.stdin.write(oid + b"\n")
            git.stdin.flush()
            _, kind, size = git.stdout.readline().split()
            if kind != b"blob":
                raise ValueError(f"expected file content for {path}")
            remaining = int(size)
            digest = hashlib.sha256()
            binary = False
            while remaining:
                chunk = git.stdout.read(min(remaining, 65536))
                if not chunk:
                    raise EOFError(path)
                remaining -= len(chunk)
                digest.update(chunk)
                binary |= b"\0" in chunk
            if git.stdout.read(1) != b"\n":
                raise ValueError(f"invalid Git record for {path}")
            if digest.hexdigest() in hashes:
                problems.append(f"{path}: matches a local disc or toolchain input")
            elif binary:
                problems.append(f"{path}: unexpected binary content")
        git.stdin.close()
        if git.wait():
            raise RuntimeError("git cat-file failed")
    return len(entries), problems


if __name__ == "__main__":
    count, errors = audit(ROOT)
    if errors:
        sys.exit("\n".join(errors))
    print(f"Checked {count} staged and tracked files. No ignored paths, input hashes or binary files found.")
