#!/usr/bin/env python3
"""Relink an original LIB1 member with Sony PSYLINK and compare its text to retail."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from psyq_libmatch import parse_lnk


def read_member(path, name):
    data = path.read_bytes()
    if data[:4] != b'LIB\x01':
        raise ValueError('expected a PsyQ LIB1 archive')
    offset = 4
    matches = []
    while offset < len(data):
        if offset + 20 > len(data):
            raise ValueError('truncated library entry')
        entry = data[offset:offset + 8].decode('ascii').rstrip(' \0')
        start, length = struct.unpack_from('<II', data, offset + 12)
        if not 20 <= start < length or offset + length > len(data):
            raise ValueError('invalid library entry extent')
        if entry.upper() == name.upper():
            matches.append(data[offset + start:offset + length])
        offset += length
    if len(matches) != 1 or matches[0][:4] != b'LNK\x02':
        raise ValueError(f'expected one LNK2 member named {name}, found {len(matches)}')
    return matches[0]


def assignments(values, pattern):
    result = {}
    for value in values:
        name, sep, literal = value.partition('=')
        if not sep or not re.fullmatch(pattern, name) or name in result:
            raise ValueError(f'invalid or duplicate assignment {value!r}')
        addr = int(literal, 0)
        if not 0 <= addr <= 0xffffffff:
            raise ValueError(f'address out of range in {value!r}')
        result[name] = addr
    return result


def text_ranges(values, size):
    """Parse OFFSET:LENGTH member-text ranges, or select the complete text by default."""
    if not values:
        return [(0, size)]
    result = []
    for value in values:
        offset_text, sep, length_text = value.partition(':')
        if not sep:
            raise ValueError(f'invalid text range {value!r}; expected OFFSET:LENGTH')
        offset = int(offset_text, 0)
        length = int(length_text, 0)
        if offset < 0 or length <= 0 or offset + length > size:
            raise ValueError(f'text range {value!r} falls outside the {size}-byte member')
        result.append((offset, length))
    return result


def verify(args):
    obj = read_member(args.archive, args.member)
    imports = {}
    sections, names, labels, _, _ = parse_lnk(obj, 0, imports=imports)
    text_id, = [index for index, name in names.items() if name == '.text']
    size = len(sections[text_id])
    symbols = assignments(args.symbol, r'[A-Za-z_][A-Za-z_0-9]*')
    layout = assignments(args.section, r'\.[A-Za-z][A-Za-z_0-9]*')
    if set(symbols) != set(imports.values()):
        raise ValueError(f'the member imports {sorted(imports.values())}')
    if set(layout) - set(names.values()) or '.text' in layout:
        raise ValueError('section origins must name a non-text section in this member')

    image = args.image.read_bytes()
    if len(image) < 2048 or image[:8] != b'PS-X EXE':
        raise ValueError('expected a retail PS-X EXE image')
    base, payload_size = struct.unpack_from('<II', image, 0x18)
    offset = args.address - base
    if not size or offset < 0 or offset + size > payload_size or len(image) < 2048 + payload_size:
        raise ValueError('member text falls outside the declared executable payload')
    expected = image[2048 + offset:2048 + offset + size]
    selected = text_ranges(args.range, size)

    lines = [f'\torg ${args.address:08x}', 'code group', '\tsection .text,code']
    for index, (name, address) in enumerate(layout.items()):
        lines.extend([f'g{index} group obj(${address:08x})', f'\tsection {name},g{index}'])
    for name in names.values():
        if name != '.text' and name not in layout:
            lines.append(f'\tsection {name},code')
    lines.extend(f'{name} equ ${address:08x}' for name, address in symbols.items())
    lines.append('\tinclude m.obj')
    with tempfile.TemporaryDirectory() as folder:
        work = Path(folder)
        (work / 'm.obj').write_bytes(obj)
        (work / 'm.lnk').write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))
        subprocess.run([args.wibo.resolve(), args.psylink.resolve(), '/p', '/c', '/m',
                        '@m.lnk,m.bin,,m.map'], cwd=work, check=True)
        link_map = (work / 'm.map').read_text()
        ranges = re.findall(r'^\s*([\dA-F]+) ([\dA-F]+) ([\dA-F]+) ([\dA-F]+) code\s+\.text\s*$',
                            link_map, re.MULTILINE)
        bounds = (args.address, args.address + size - 1, size, args.address)
        if len(ranges) != 1 or tuple(int(x, 16) for x in ranges[0]) != bounds:
            raise ValueError('PSYLINK map does not cover the expected full text range')
        linked = (work / 'm.bin').read_bytes()[:size]
    if len(linked) != size:
        raise ValueError('PSYLINK output is shorter than the mapped text')
    for start, length in selected:
        sdk_range = linked[start:start + length]
        retail_range = expected[start:start + length]
        if sdk_range != retail_range:
            i = next(i for i, (a, b) in enumerate(zip(retail_range, sdk_range)) if a != b)
            raise ValueError(f'first difference in +0x{start:X}:0x{length:X} at '
                             f'+0x{start + i:X}, retail {retail_range[i]:02X}, '
                             f'SDK {sdk_range[i]:02X}')
        print(f'{args.member} text +0x{start:X}:0x{length:X} at '
              f'0x{args.address + start:08X}, {length} exact bytes, '
              f'SHA-256 {sha256(sdk_range).hexdigest()}')
    for section, pos, name in labels:
        if section == text_id and pos < size:
            print(f'  0x{args.address + pos:08X}  {name}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('member')
    parser.add_argument('address', type=lambda s: int(s, 0))
    parser.add_argument('--psylink', type=Path, required=True)
    parser.add_argument('--wibo', type=Path, default=Path(__file__).resolve().parent / 'psyq_real/wibo')
    parser.add_argument('--image', type=Path, default=Path('SCUS_942.49'))
    parser.add_argument('--section', metavar='.SECTION=ADDRESS', action='append', default=[])
    parser.add_argument('--symbol', metavar='IMPORT=ADDRESS', action='append', default=[])
    parser.add_argument('--range', metavar='OFFSET:LENGTH', action='append', default=[],
                        help='verify one member-text subrange; repeat for additional ranges')
    try:
        verify(parser.parse_args())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'{error}\n')
