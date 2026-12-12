#!/usr/bin/env python3
"""Authoritative per-function index built from BUILT OBJECT SYMBOLS (nm -S),
NOT `nonmatching func_X, 0xSIZE` marker comments.

The marker-comment path is the documented source of stale-queue / undercount bugs
(already-carved funcs reappear, padding nops rank as candidates, funcs without a
marker are invisible). This module is the single ground-truth replacement, shared
by cdiff.py, classify_residual.py, structural_census.py, perm_triage_run.py and
find_rotation_seeds.py.

Ground truth: a function is a global text symbol with an address-based name
or a type:func entry in symbol_addrs.txt. Index keys retain the address-based name.
  - symbol lives in build/asm/**/*.o     -> uncarved (still assembled)   status='asm'
  - symbol lives in build/sdkobj/**/*.o  -> verified SDK object reuse    status='sdkobj'
  - symbol lives in build/src/**/*.o     -> carved as C                  status='carved'
    (unless src/<...>.c that defines it is an INCLUDE_ASM stub -> status='stub')
Size comes from `nm -S` (ground-truth ROM function length), never from markers.

Per function (FuncInfo dict):
  name, vram, size, status ('carved'|'stub'|'sdkobj'|'asm'),
  asm_path (asm/<X>.s for uncarved, else None),
  psyq (bool: Sony SDK library code), padding (bool: nop-only body).

Library API:
  index()                      -> {name: FuncInfo}             (cached)
  get(name)                    -> FuncInfo | None
  size_of(name)                -> int | None                  (bytes; ground truth)
  asm_path_of(name)            -> str | None
  uncarved(game_only=True)     -> [FuncInfo] sorted by vram    (worklist)
Helpers mirror status.sh / m2c_census.worklist so all tools agree.

CLI:
  tools/func_index.py                  # summary counts (like status.sh)
  tools/func_index.py <name>           # one function's record
  tools/func_index.py --uncarved       # uncarved game funcs (worklist), by size desc
  tools/func_index.py --json           # full index as JSON
"""
import os, re, glob, subprocess, sys, json, functools
from pathlib import Path

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
NM = "mipsel-linux-gnu-nm"
# `nm -S` prints "<addr> <size> T <name>" but omits the size column for symbols
# whose size is unknown ("<addr> T <name>"); make the size group optional so the
# set of T func_ symbols matches plain `nm` exactly (status.sh parity).
SYM_RE = re.compile(r"^[0-9a-f]+\s+(?:([0-9a-f]+)\s+)?T\s+(\w+|\.L[0-9A-Fa-f]{8})$")


@functools.lru_cache(maxsize=1)
def _declared_functions():
    with open(os.path.join(ROOT, "symbol_addrs.txt")) as symbols:
        entries = re.findall(
            r"^(\w+)\s*=\s*0x([\da-fA-F]+);[^\n]*\btype:func\b",
            symbols.read(), re.M,
        )
    return {name: f"func_{int(address, 16):08X}" for name, address in entries}


def canonical_function_name(symbol):
    """Return the address-based name for a declared function symbol."""
    return _declared_functions().get(symbol, symbol)


def _nm_sizes(objs):
    """{name: (size|None, objfile)} for `T func_` symbols across objs, one nm call.

    `nm -S file1 file2 ...` prints a `path:` header before each file's symbols
    (and only for files that have >1 in the list); we track the current file."""
    res = {}
    if not objs:
        return res
    out = subprocess.run([NM, "-S", "--special-syms", *objs], capture_output=True, text=True).stdout
    cur = objs[0] if len(objs) == 1 else None
    for ln in out.splitlines():
        if ln.endswith(".o:"):
            cur = ln[:-1]
            continue
        m = SYM_RE.match(ln)
        if m:
            name = canonical_function_name(m.group(2))
            # Splat also emits sized function symbols with assembler-local spelling.
            if name.startswith(".L") and m.group(1):
                name = "func_" + name[2:].upper()
            if not re.fullmatch(r"func_[0-9A-Fa-f]{8}", name):
                continue
            res[name] = (int(m.group(1), 16) if m.group(1) else None, cur)
    return res


def _asm_path(obj):
    return obj.replace("build/asm/", "asm/", 1)[:-2] + ".s"


_NOP_TXT = {}
def _is_nop_padding(name, sfile):
    """True iff every instruction in func `name`'s body (in sfile) is `nop`.

    spimdisasm labels lone-nop alignment runs as func_ symbols; those already
    'match' as asm and are not game code."""
    if not sfile or not os.path.exists(sfile):
        return False
    if sfile not in _NOP_TXT:
        _NOP_TXT[sfile] = Path(sfile).read_text(errors="ignore")
    txt = _NOP_TXT[sfile]
    address = name.removeprefix("func_")
    mm = re.search(r"glabel (?:func_|\.L)%s\b(.*?)(?:glabel |endlabel|\Z)" % re.escape(address),
                   txt, re.S)
    if not mm:
        return False
    insns = re.findall(r"/\*[^*]+\*/\s+(\S+)", mm.group(1))
    return bool(insns) and all(i == "nop" for i in insns)


def _names_from(*paths):
    out = set()
    for p in paths:
        fp = os.path.join(ROOT, p)
        if os.path.exists(fp):
            for ln in Path(fp).read_text(errors="ignore").splitlines():
                m = re.match(r"(func_[0-9A-Fa-f]{8})", ln)
                if m:
                    out.add(m.group(1))
    return out


def _psyq_set():
    # Sony PsyQ SDK library code (libgpu/libcd/libc2/...).
    return _names_from("tools/psyq_lib_matches.txt")


def _libgcc_set():
    # GCC libgcc runtime support (compiler-emitted soft routines, libgcc.a).
    return _names_from("tools/libgcc_matches.txt")


def _stub_funcs():
    """func_ names defined by an INCLUDE_ASM stub src/*.c (carved-as-src but asm)."""
    out = set()
    for f in glob.glob(os.path.join(ROOT, "src/*.c")):
        # Tolerate a src file vanishing between glob and open: concurrent
        # triage/census jobs transiently write+remove src/<func>.c temp files,
        # so a globbed path can disappear mid-iteration (TOCTOU).
        try:
            txt = Path(f).read_text(errors="ignore")
        except FileNotFoundError:
            continue
        # Only the func that is the ARGUMENT to INCLUDE_ASM is a stub. Matching
        # any `func_*` token in the file mis-flags carved funcs merely MENTIONED
        # in a comment (e.g. "carved func_8006160C") as stubs, silently
        # corrupting the counts.
        for m in re.finditer(r"INCLUDE_ASM\s*\([^,]*,\s*(func_[0-9A-Fa-f]{8})", txt):
            out.add(m.group(1))
    return out


def _linked_objects():
    """The (asm_objs, src_objs, sdkobj_objs, sdkfunc_objs) actually referenced by the link script —
    the true ground truth for carved-vs-sdkobj-vs-sdkfunc-vs-asm. Immune to orphan build/src/*.o
    left behind by direct `make build/src/X.o` runs (cdiff/sweep testing), which is what makes
    build/src/*.o-existence an unreliable 'carved' signal. Falls back to globbing
    if the .ld is missing (un-split tree), accepting the orphan risk there."""
    ld = os.path.join(ROOT, "scus_942.49.ld")
    if not os.path.exists(ld):
        return (glob.glob("build/asm/**/*.o", recursive=True),
                glob.glob("build/src/**/*.o", recursive=True),
                glob.glob("build/sdkobj/**/*.o", recursive=True),
                glob.glob("build/sdkfunc/**/*.o", recursive=True))
    txt = Path(ld).read_text()
    objs = set(re.findall(r"build/(?:src|asm|sdkobj|sdkfunc)/[^\s\)]+\.o", txt))
    asm = sorted(o for o in objs if o.startswith("build/asm/"))
    src = sorted(o for o in objs if o.startswith("build/src/"))
    sdkobj = sorted(o for o in objs if o.startswith("build/sdkobj/"))
    sdkfunc = sorted(o for o in objs if o.startswith("build/sdkfunc/"))
    return asm, src, sdkobj, sdkfunc


@functools.lru_cache(maxsize=1)
def index():
    """{name: FuncInfo}. Built once from LINKED objects; cached for the process."""
    cwd = os.getcwd()
    os.chdir(ROOT)
    try:
        asm_objs, src_objs, sdkobj_objs, sdkfunc_objs = _linked_objects()
        asm = _nm_sizes(asm_objs)
        src = _nm_sizes(src_objs)
        sdkobj = _nm_sizes(sdkobj_objs)
        sdkfunc = _nm_sizes(sdkfunc_objs)
        psyq = _psyq_set()
        libgcc = _libgcc_set()
        stubs = _stub_funcs()
        idx = {}
        for name, (size, obj) in asm.items():
            sp = _asm_path(obj)
            if obj.startswith("build/asm/game/"):
                status = "game_asm"
            elif obj.startswith("build/asm/sdk/"):
                status = "hasm"
            else:
                status = "asm"
            idx[name] = dict(name=name, vram=int(name[5:], 16), size=size,
                             status=status, asm_path=sp, obj=obj,
                             psyq=name in psyq, libgcc=name in libgcc,
                             padding=(status == "asm" and size is not None and size <= 0x10
                                      and _is_nop_padding(name, sp)))
        for name, (size, obj) in sdkobj.items():
            idx[name] = dict(name=name, vram=int(name[5:], 16), size=size,
                             status="sdkobj", asm_path=None, obj=obj,
                             psyq=name in psyq, libgcc=name in libgcc, padding=False)
        for name, (size, obj) in sdkfunc.items():
            idx[name] = dict(name=name, vram=int(name[5:], 16), size=size,
                             status="sdkfunc", asm_path=None, obj=obj,
                             psyq=True, libgcc=name in libgcc, padding=False)
        for name, (size, obj) in src.items():
            # carved symbol wins over any stale asm symbol of the same name
            idx[name] = dict(name=name, vram=int(name[5:], 16), size=size,
                             status="stub" if name in stubs else "carved",
                             asm_path=None, obj=obj,
                             psyq=name in psyq, libgcc=name in libgcc, padding=False)
        return idx
    finally:
        os.chdir(cwd)


def get(name):
    return index().get(_declared_functions().get(name, name))


def size_of(name):
    fi = get(name)
    return fi["size"] if fi else None


def asm_path_of(name):
    fi = get(name)
    return fi["asm_path"] if fi else None


def uncarved(game_only=True, include_game_asm=False):
    """Uncarved (status=='asm') funcs, sorted by vram. game_only drops PsyQ + padding."""
    statuses = ("asm", "game_asm") if include_game_asm else ("asm",)
    out = [fi for fi in index().values() if fi["status"] in statuses]
    if game_only:
        out = [fi for fi in out
               if not fi["psyq"] and not fi.get("libgcc") and not fi["padding"]]
    return sorted(out, key=lambda f: f["vram"])


def _summary():
    idx = index()
    carved = [f for f in idx.values() if f["status"] == "carved"]
    stub = [f for f in idx.values() if f["status"] == "stub"]
    sdkobj = [f for f in idx.values() if f["status"] == "sdkobj"]
    sdkfunc = [f for f in idx.values() if f["status"] == "sdkfunc"]
    game_asm = [f for f in idx.values() if f["status"] == "game_asm"]
    hasm = [f for f in idx.values() if f["status"] == "hasm"]
    asm = [f for f in idx.values() if f["status"] == "asm"]
    game = [f for f in asm if not f["psyq"] and not f.get("libgcc") and not f["padding"]]
    psyq = [f for f in asm if f["psyq"]]
    libgcc = [f for f in asm if f.get("libgcc")]
    pad = [f for f in asm if f["padding"]]
    mass = sum(f["size"] or 0 for f in game)
    game_asm_mass = sum(f["size"] or 0 for f in game_asm)
    total = len(idx)
    print("=== TM3 func_index (from built objects) ===")
    print(f"  src symbols ex. stubs: {len(carved)}")
    print(f"  INCLUDE_ASM stubs   : {len(stub)}")
    print(f"  project game asm    : {len(game_asm)} ({game_asm_mass} bytes; 0 C credit)")
    print(f"  source SDK asm (hasm): {len(hasm)}")
    print(f"  verified SDK objects: {len(sdkobj)}")
    print(f"  verified SDK funcs  : {len(sdkfunc)}")
    print(f"  uncarved (asm)      : {len(asm)}  = {len(game)} game + {len(psyq)} PsyQ"
          f" + {len(libgcc)} libgcc + {len(pad)} padding")
    print(f"  TOTAL indexed symbols: {total}")
    print(f"  uncarved GAME mass  : {mass} bytes ({mass/1024:.0f} KB)")
    print(f"\n  top 10 uncarved game funcs by size:")
    for f in sorted(game, key=lambda x: -(x["size"] or 0))[:10]:
        print(f"    {f['name']}  0x{f['size']:X} ({f['size']}b)  {f['asm_path']}")


if __name__ == "__main__":
    args = sys.argv[1:]
    if not args:
        _summary()
    elif args[0] == "--json":
        print(json.dumps(index(), indent=1))
    elif args[0] == "--uncarved":
        for f in sorted(uncarved(), key=lambda x: -x["size"]):
            print(f"{f['name']}\t0x{f['size']:X}\t{f['asm_path']}")
    else:
        fi = get(args[0])
        print(json.dumps(fi, indent=1) if fi else f"{args[0]}: not in index")
