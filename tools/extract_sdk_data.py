"""Link one verified data section of a PsyQ archive member.

The member may also contain code already owned by another translation unit.
Archive pointer expressions are linked against their named owners in the game.
"""
import argparse
import csv
import hashlib
from pathlib import Path
import subprocess
import tempfile

from extract_sdk_func import decode_lnk_expr
from psyq_libmatch import parse_lnk
from verify_sdk_text import read_member

ROOT = Path(__file__).resolve().parents[1]
RECEIPTS = ROOT / 'docs/sdk_data_sections.csv'


def pointer_expression(expr, names, imports):
    # SNMAIN stores sect(name) and sectend(name) - sect(name). LNK serializes
    # the right operand first. Both operands must name the same output section.
    if len(expr) == 3 and expr[0] == 12:
        return names[int.from_bytes(expr[1:3], 'little')] + ':start'
    if (len(expr) == 7 and expr[:2] == bytes((46, 12)) and expr[4] == 22
            and expr[2:4] == expr[5:7]):
        return names[int.from_bytes(expr[2:4], 'little')] + ':size'
    _, name, addend = decode_lnk_expr(expr, names, imports)
    return f'{name}+{addend:#x}'


def extract(stem, archive, output):
    with RECEIPTS.open(newline='') as receipts:
        row, = (r for r in csv.DictReader(receipts) if r['object'] == stem)
    if hashlib.sha256(archive.read_bytes()).hexdigest() != row['archive_sha256']:
        raise ValueError(f'unverified archive for {stem}')
    member = read_member(archive, row['member'])
    if hashlib.sha256(member).hexdigest() != row['member_sha256']:
        raise ValueError(f'unverified member for {stem}')
    imports, patches = {}, []
    sections, names, exports, _, end = parse_lnk(member, 0, imports=imports, patches=patches)
    sid, = (i for i, name in names.items() if name == row['section'])
    data = sections[sid]
    size = int(row['bytes'])
    start = int(row['section_offset'] or '0', 0)
    stop = start + size
    if end != len(member) or not 0 <= start < stop <= len(data):
        raise ValueError(f'unexpected extent in {stem}')
    if not row['section_offset'] and size != len(data):
        raise ValueError(f'incomplete section in {stem}')
    if hashlib.sha256(data).hexdigest() != row['section_sha256']:
        raise ValueError(f'unverified section for {stem}')

    section = {'.data': '.data', '.rdata': '.rodata', '.sdata': '.sdata', '.sbss': '.sdata'}[names[sid]]
    flags = 'a' if section == '.rodata' else 'aw'
    asm = [f'.section {section},"{flags}",@progbits', '.balign 4', '.Lsection:']
    symbols = {name: offset - start for sec, offset, name in exports
               if sec == sid and start <= offset < stop}
    for entry in row['extra_symbols'].split():
        name, offset = entry.split('=')
        if name in symbols:
            raise ValueError(f'duplicate symbol {name}')
        symbols[name] = int(offset, 0)
    for name, offset in symbols.items():
        if not 0 <= offset < size:
            raise ValueError(f'{name} outside {stem}')
        asm.extend([f'.globl {name}', f'.type {name}, @object', f'.set {name}, .Lsection+{offset}'])
    with tempfile.TemporaryDirectory() as tmp:
        directory = Path(tmp)
        (directory / 'member.bin').write_bytes(data)
        targets = dict(pair.split('=') for pair in row['relocation_targets'].split())
        used = set()
        cursor = start
        for _, offset, kind, expr in sorted(p for p in patches if p[0] == sid):
            if offset + 4 <= start or offset >= stop:
                continue
            if kind != 16 or offset % 4 or not cursor <= offset <= stop - 4:
                raise ValueError(f'invalid pointer relocation at {offset:#x} in {stem}')
            key = pointer_expression(expr, names, imports)
            symbol = targets[key]
            used.add(key)
            if offset > cursor:
                asm.append(f'.incbin "member.bin", {cursor}, {offset - cursor}')
            asm.append(f'.word {symbol}')
            cursor = offset + 4
        if set(targets) != used:
            raise ValueError(f'unused relocation target in {stem}')
        if cursor < stop:
            asm.append(f'.incbin "member.bin", {cursor}, {stop - cursor}')
        (directory / 'section.s').write_text('\n'.join(asm) + '\n')
        subprocess.run(['mipsel-linux-gnu-as', '-EL', '-mips1', '-no-pad-sections',
                        '-o', str(output.resolve()), 'section.s'], cwd=directory, check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stem')
    parser.add_argument('archive', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    extract(args.stem, args.archive, args.output)
