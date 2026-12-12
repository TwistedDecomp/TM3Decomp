"""Convert SNMAIN from a user-provided LIBSN archive into relocatable GNU assembly."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct

from psyq_libmatch import parse_lnk
from verify_sdk_text import read_member


MEMBER_SHA256 = 'a3bb95aa5c17e7abdc38651dbcf9dc7d810e341ffa5eac33ea9eae5c91408640'
RELOCATIONS = {74: 'R_MIPS_26', 82: 'R_MIPS_HI16', 84: 'R_MIPS_LO16'}
# These are symbol names in the shared linker layout. They move at link time
# in the original US release. Section references are LNK2 expressions.
SYMBOLS = {
    'InitHeap': 'func_8006249C', 'main': 'main',
    '_stacksize': 'D_80087B34', '_ramsize': 'D_80087B38',
    '.sbss': 'D_80089AB8', '.bss.end': 'D_800D8CC8', '.sdata': '_gp',
    '.ctors': 'D_800894C0', '.dtors': 'D_800894C0',
    '.data+0': 'D_80087B10', '.data+4': 'D_80087B14',
    '.data+8': 'D_80087B18', '.sbss+0': 'D_80089D00',
}


def target(expr, imports, sections):
    opcode, index = struct.unpack_from('<BH', expr)
    if opcode == 2:
        return imports[index]
    if opcode == 12:
        return sections[index]
    if opcode == 22:
        return sections[index] + '.end'
    if expr.startswith(b'\x2c\x04'):
        section, literal, offset = struct.unpack_from('<HBI', expr, 2)
        if literal == 0:
            return f'{sections[section]}+{offset}'
    # Both constructor lists are empty. (end - base) / 4 is zero.
    for sid, name in sections.items():
        if name in ('.ctors', '.dtors') and expr == struct.pack('<BBIBBHBH', 50, 0, 4, 46, 12, sid, 22, sid):
            return None
    raise ValueError(f'unexpected startup relocation {expr.hex()}')


def convert(archive):
    obj = read_member(archive, 'SNMAIN')
    if sha256(obj).hexdigest() != MEMBER_SHA256:
        raise ValueError('expected SNMAIN from the PsyQ 4.5 LIBSN.LIB in the input manifest')
    imports, patches = {}, []
    data, names, exports, _, _ = parse_lnk(obj, 0, imports=imports, patches=patches)
    text_id, = [i for i, name in names.items() if name == '.text']
    labels = {offset: name for sid, offset, name in exports if sid == text_id}
    lines = ['.text', '.globl func_8006231C', 'func_8006231C:']
    for offset in range(0, len(data[text_id]), 4):
        if offset in labels:
            name = labels[offset]
            lines.extend([f'.globl {name}', f'.type {name}, @function', name + ':'])
        word, = struct.unpack_from('<I', data[text_id], offset)
        lines.append(f'    .word 0x{word:08x}')
    starts = sorted(labels)
    for start, end in zip(starts, starts[1:] + [len(data[text_id])]):
        lines.append(f'.size {labels[start]}, {end - start}')
    lines.append(f'.size func_8006231C, {starts[1]}')
    for sid, offset, kind, expr in patches:
        if sid == text_id:
            ref = target(expr, imports, names)
            if ref is not None:
                lines.append(f'.reloc func_8006231C + {offset}, {RELOCATIONS[kind]}, {SYMBOLS[ref]}')
    return '\n'.join(lines) + '\n'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    args.output.write_text(convert(args.archive))
