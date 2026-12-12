#!/usr/bin/env python3
"""Move linker-script input-section lines per tools/ld_placements.txt.
Run by `make split` after splat. Hard-fails if a line or anchor is missing,
so a yaml change can't silently break a placement."""
import sys, re

ld = sys.argv[1] if len(sys.argv) > 1 else 'scus_942.49.ld'
lines = open(ld).read().split('\n')
for rule in open('tools/ld_placements.txt'):
    rule = rule.split('#')[0].strip()
    if not rule:
        continue
    mp = re.match(r'provide\s+(\w+)\s+before\s+(\S+\(\S+\))$', rule)
    if mp:
        sym, anchor = mp.group(1), f'        {mp.group(2)};'
        assert anchor in lines, f'anchor not in {ld}: {anchor.strip()}'
        lines.insert(lines.index(anchor), f'        PROVIDE({sym} = .);')
        continue
    ma = re.match(r'(provide|alias)\s+(\w+)\s*=\s*(\w+(?:\s*[+-]\s*\w+)?)$', rule)
    if ma:
        op, name, target = ma.groups()
        assignment = f'{name} = {target}'
        lines.append(f'PROVIDE({assignment});' if op == 'provide' else f'{assignment};')
        continue
    m = re.match(r'(\S+\(\S+\))\s+(before|after)\s+(\S+\(\S+\))$', rule)
    assert m, f'bad rule: {rule}'
    mover, anchor = f'        {m.group(1)};', f'        {m.group(3)};'
    assert mover in lines, f'not in {ld}: {mover.strip()}'
    assert anchor in lines, f'anchor not in {ld}: {anchor.strip()}'
    lines.remove(mover)
    lines.insert(lines.index(anchor) + (m.group(2) == "after"), mover)
# Match these inputs before splat's catch-all discard.
lines.insert(lines.index('    /DISCARD/ :'), '    INCLUDE config/runtime_bss.ld')
open(ld, 'w').write('\n'.join(lines))
print(f'fix_ld_placements: applied {ld}')
