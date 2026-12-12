#!/usr/bin/env python3
"""Audit which 'carved (real C)' functions are actually whole-body __asm__ wrappers.

func_index counts a function as carved==real-C purely by where its symbol is
defined (build/src vs build/asm) — it does NOT check whether the src/*.c body is
readable C or the target assembly embedded in a C shell. This tool flags the
latter so the "real C" count means what it says.

A WRAPPER = the executable body is (almost) entirely inside __asm__ strings with
negligible real-C logic (<=4 non-decl C statements) and >=15 asm instructions.
  - PURE-INTEGER wrapper: no cop2 -> a readable-C decomp is possible; this is the
    clearest "asm relabeled as C" case.
  - GTE/cop2 wrapper: contains cop2 ops (which gcc-2.7.2 can only emit via asm),
    but the WHOLE frame + integer logic + control flow is also hand-asm, so it is
    still not readable C (the legitimate GTE form is real C with cop2 __asm__ ops
    only for the GTE instructions).

Usage: python3 tools/audit_asm_wrappers.py [--list] [--queue]
  --queue  emit tools/wrapper_decomp_queue.txt: the pure-integer wrappers as a
           per-FUNCTION carve worklist (these are asm relabeled as C — the only
           "carved" funcs that still need real decompilation for the port goal).
"""
import glob, re, os, sys

ASM_INSN = re.compile(r'\b(lw|sw|lh|sh|lbu?|s[bh]|addi?u?|subu?|and?i?|x?ori?|'
                      r's[lr][la]v?|slti?u?|jal|jr|beqz?|bnez?|b[gl]t?e?z|move|'
                      r'li|lui|nop|mult?u?|divu?|mf?[lh][io]|nor|negu?|'
                      r'cop2|mtc2|mfc2|ctc2|cfc2|lwc2|swc2)\b')
COP2 = re.compile(r'\b(cop2|mtc2|mfc2|ctc2|cfc2|lwc2|swc2|RTPS|RTPT|NCLIP|AVSZ|GPF|GPL)\b')

BIOS_PAT = re.compile(  # raw kernel-interface idioms: only Sony hand-asm has these
    r'addiu\$t2,\$zero,0x[ABC]0(?:jr|jalr)\$t2'   # A0/B0/C0 table call
    r'|syscall')

def _handasm_set():
    """Curated hand-asm lib funcs the patterns can't catch (tools/handasm_lib.txt)."""
    out = set()
    fp = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'handasm_lib.txt')
    if os.path.exists(fp):
        for ln in open(fp):
            m = re.match(r'(func_[0-9A-Fa-f]{8})', ln)
            if m:
                out.add(m.group(1))
    return out

_HANDASM = _handasm_set()


def classify(path):
    with open(path, errors='ignore') as source:
        txt = source.read()
    if '__asm__' not in txt and 'asm volatile' not in txt:
        return None
    lines = txt.splitlines()
    asm_ins = sum(1 for l in lines
                  if re.match(r'\s*"\s*[a-z.]', l) and ASM_INSN.search(l))
    realc = 0
    for l in lines:
        s = l.strip()
        if s.startswith(('"', '//', '/*', '*')):
            continue
        if re.search(r'\b(if|for|while|return|else)\b', s):
            realc += 1
        elif (re.search(r'=[^=]|\w+\s*\(', s) and s.endswith(';')
              and '__asm__' not in s and 'register' not in s):
            realc += 1
    # kernel-interface hand-asm: raw A0/B0/C0 table calls and syscalls appear
    # ONLY in Sony's hand-written libapi source (game code calls the stubs via
    # jal), so any size counts — the 15-insn gate would miss the 3-insn stubs.
    squash = re.sub(r'["\s]|\\n|\\t', '', txt)
    if realc <= 4 and asm_ins >= 3 and (
            BIOS_PAT.search(squash) or any(n in path for n in _HANDASM)):
        return ('bios', asm_ins, realc)
    if asm_ins >= 15 and realc <= 4:
        return ('gte' if COP2.search(txt) else 'pure', asm_ins, realc)
    # whole-body asm with ZERO real-C statements is a wrapper at ANY size
    # (cont.190e: 6-insn cop0 stubs must not count as true-match C)
    if asm_ins >= 3 and realc == 0:
        return ('gte' if COP2.search(txt) else 'pure', asm_ins, realc)
    return None

def main():
    pure, gte, bios = [], [], []
    for f in sorted(glob.glob('src/*.c')):
        r = classify(f)
        if not r:
            continue
        {'gte': gte, 'pure': pure, 'bios': bios}[r[0]].append(
            (os.path.basename(f), r[1], r[2]))
    tot = len(pure) + len(gte) + len(bios)
    print(f"whole-body asm wrappers counted as 'carved (real C)': {tot}")
    print(f"  pure-integer (readable-C decomp possible; asm-relabel): {len(pure)}")
    print(f"  GTE/cop2 (cop2 needs asm, but frame+logic also hand-asm): {len(gte)}")
    print(f"  BIOS/kernel-interface hand-asm (Sony libapi; port layer): {len(bios)}")
    if '--queue' in sys.argv:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import func_index
        rows = []
        for fi in func_index.index().values():
            if fi["status"] != "carved":
                continue
            src = fi["obj"].replace("build/src/", "src/", 1)[:-2] + ".c"
            if os.path.basename(src) in {p[0] for p in pure}:
                rows.append((fi["size"] or 0, fi["name"], src))
        with open("tools/wrapper_decomp_queue.txt", "w") as fh:
            fh.write("# Pure-integer __asm__ wrapper funcs = asm relabeled as C; each needs a\n"
                     "# REAL readable-C carve (port blocker). Regen: audit_asm_wrappers.py --queue\n"
                     "# size_bytes\tfunc\tsrc_file  (smallest first — cheapest carves first)\n")
            for size, name, src in sorted(rows):
                fh.write(f"{size}\t{name}\t{src}\n")
        print(f"wrote tools/wrapper_decomp_queue.txt ({len(rows)} funcs)")
    if '--list' in sys.argv:
        print("\nPURE-INTEGER WRAPPERS:")
        for n, a, r in sorted(pure, key=lambda x: -x[1]):
            print(f"  {n:32} asm_ins={a:4} realC={r}")
        print("\nGTE/COP2 WRAPPERS:")
        for n, a, r in sorted(gte, key=lambda x: -x[1]):
            print(f"  {n:32} asm_ins={a:4}")

if __name__ == '__main__':
    os.chdir(os.path.join(os.path.dirname(__file__), '..'))
    main()
