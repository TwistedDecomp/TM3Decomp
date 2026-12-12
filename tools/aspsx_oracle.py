#!/usr/bin/env python3
"""
Run a locally installed PsyQ compiler and ASPSX on Linux through wibo.

The command-line default is PsyQ 4.3. The game build uses stock PsyQ 4.4.
The verification tools select a compiler for each object. The wrappers
supply writable temporary directories and CRLF input to the Windows tools.

  tools/aspsx_oracle.py cc1  SEED.c   [-- cc1flags...]      # real cc1psx -> .s (stdout)
  tools/aspsx_oracle.py aspsx INPUT.s  [-- aspsxflags...]   # real ASPSX -> instruction words
  tools/aspsx_oracle.py pipe SEED.c   [--cc1 'flags'] [--as 'flags']  # cc1psx | ASPSX -> words
"""
import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
PSYQ = REPO / "tools" / "psyq_real"
WIBO = PSYQ / "wibo"
CC1PSX = PSYQ / "4.3" / "cc1psx.exe"
ASPSX = PSYQ / "4.3" / "ASPSX.EXE"
CPP = REPO / "tools" / "old-gcc" / "cpp"

sys.path.insert(0, str(REPO / "tools" / "maspsx-upstream" / "aspsx"))
import util  # noqa: E402  (read_text_section / PSYLINK .obj parser)


def _check_binaries():
    missing = [p for p in (WIBO, CC1PSX, ASPSX) if not p.exists()]
    if missing:
        sys.exit(
            "missing oracle binaries (gitignored, fetch locally):\n  "
            + "\n  ".join(str(m) for m in missing)
            + "\n  wibo:   github.com/decompals/wibo (asset wibo-x86_64)\n"
            "  ASPSX/cc1psx: mkst/esa psyq-binaries (psyq4.3.tar.gz)"
        )


def _wibo_env():
    env = dict(os.environ)
    env["TMPDIR"] = env["TMP"] = env["TEMP"] = "/tmp"  # gotcha #1
    return env


def compiler_path(version):
    name = "CC1PSX.EXE" if version in ("4.5", "4.6") else "cc1psx.exe"
    return PSYQ / version / name


def run_cc1psx(seed_or_i: Path, flags, workdir: Path) -> Path:
    """Preprocess (if .c) and run the real cc1psx. Returns path to the .s (CRLF)."""
    if seed_or_i.suffix == ".c":
        i = workdir / (seed_or_i.stem + ".i")
        with open(i, "w") as f:
            subprocess.run(
                [str(CPP), "-nostdinc", "-undef", "-I", str(REPO / "include"), str(seed_or_i)],
                stdout=f, stderr=subprocess.DEVNULL, check=True,
            )
    else:
        i = seed_or_i
    i_crlf = workdir / (i.stem + "_crlf.i")
    i_crlf.write_bytes(i.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
    out_s = workdir / (i.stem + "_real.s")
    cmd = [str(WIBO), str(CC1PSX), "-quiet", *flags, str(i_crlf), "-o", str(out_s)]
    subprocess.run(cmd, cwd="/tmp", env=_wibo_env(), check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    if not out_s.exists():
        sys.exit("cc1psx produced no output (see gotcha #1: TMP must be writable)")
    return out_s


def assemble_object(asm: Path, flags, workdir: Path) -> Path:
    """Run ASPSX and retain the complete LNK object, including relocations."""
    # CRLF + reachable include/ (gotchas #2, #3)
    work_s = workdir / asm.name
    work_s.write_bytes(asm.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
    inc = workdir / "include"
    if not inc.exists():
        shutil.copytree(REPO / "include", inc)
    obj = workdir / (asm.stem + ".obj")
    obj.unlink(missing_ok=True)
    cmd = [str(WIBO), str(ASPSX), "-quiet", *flags, "-o", obj.name, work_s.name]
    subprocess.run(cmd, cwd=str(workdir), env=_wibo_env(), check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    if not obj.exists():
        sys.exit(f"ASPSX produced no .obj for {asm}")
    return obj


def run_aspsx(asm: Path, flags, workdir: Path) -> list[int]:
    obj = assemble_object(asm, flags, workdir)
    text = util.read_text_section(obj.read_bytes())
    return [int.from_bytes(text[i:i + 4], "little") for i in range(0, len(text), 4)]


def main():
    _check_binaries()
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p1 = sub.add_parser("cc1"); p1.add_argument("seed"); p1.add_argument("flags", nargs="*")
    p2 = sub.add_parser("aspsx"); p2.add_argument("asm"); p2.add_argument("flags", nargs="*")
    p3 = sub.add_parser("pipe"); p3.add_argument("seed")
    p3.add_argument("--cc1", default="-O2 -G 8"); p3.add_argument("--as", dest="asflags", default="-G8")
    args = ap.parse_args()

    with tempfile.TemporaryDirectory(dir="/tmp", prefix="oracle_") as wd:
        wd = Path(wd)
        if args.cmd == "cc1":
            print(run_cc1psx(Path(args.seed), args.flags, wd).read_text())
        elif args.cmd == "aspsx":
            for k, w in enumerate(run_aspsx(Path(args.asm), args.flags, wd)):
                print(f"{k * 4:#06x}: {w:08x}")
        elif args.cmd == "pipe":
            s = run_cc1psx(Path(args.seed), args.cc1.split(), wd)
            for k, w in enumerate(run_aspsx(s, args.asflags.split(), wd)):
                print(f"{k * 4:#06x}: {w:08x}")


if __name__ == "__main__":
    main()
