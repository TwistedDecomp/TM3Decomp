"""Check the 107 shared objects listed in docs/runtime_storage.csv against linked Rev 1 storage."""
import csv
import re
import subprocess
from collections import Counter
from functools import lru_cache

from data_byte_audit import (ELF_PATH, MAP_PATH, ROOT, RETAIL_BSS_VRAM, RETAIL_BSS_END_VRAM,
                             RETAIL_TSIZE_END_VRAM, parse_map_entries)


@lru_cache(maxsize=None)
def object_info(path):
    listing = subprocess.check_output(['mipsel-linux-gnu-objdump', '-htr', path], text=True)
    sections = {name: (int(size, 16), int(offset, 16), set(flags.split(', ')))
                for name, size, offset, flags in re.findall(
                    r'^\s*\d+ (\.\S+)\s+(\w+)\s+\w+\s+\w+\s+(\w+)\s+2\*\*\d+\n\s*([^\n]*)',
                    listing, re.M)}
    globals_ = {name: (int(address, 16), section)
                for address, section, name in re.findall(
                    r'^(\w+) g\s+\w?\s*(\S+)\s+[\da-fA-F]+ (\S+)$', listing, re.M)}
    relocs = set(re.findall(r'^RELOCATION RECORDS FOR \[(.+?)\]:', listing, re.M))
    return sections, globals_, relocs


def verify():
    with (ROOT / 'docs/runtime_storage.csv').open() as inventory:
        rows = list(csv.DictReader(inventory))
    if len({r['symbol'] for r in rows}) != len(rows) or len(rows) != 107:
        raise ValueError('expected one disposition per starting symbol')
    final_sections, linked, _ = object_info(ELF_PATH)
    placements = parse_map_entries(MAP_PATH.read_text(), include_runtime=True)
    totals = Counter()
    ranges = []
    seen_noload = set()
    for row in rows:
        name, kind = row['symbol'], row['disposition']
        a, size = int(row['address'], 16), int(row['new_runtime_bytes'])
        address, output = linked[name]
        if address != a:
            raise ValueError(f'{name}: moved from {a:#x} to {address:#x}')
        target = row['alias_target']
        if (kind == 'alias' and not target) or (target and linked[target][0] != a):
            raise ValueError(f'{name}: alias disagrees with {target}')
        if kind in ('alias', 'address marker', 'extent open'):
            if size:
                raise ValueError(f'{name}: address-only reference received storage credit')
            continue
        obj, sec = row['input_object'], row['input_section']
        path = ROOT / obj
        sections, symbols, relocs = object_info(path)
        length, file_offset, flags = sections[sec]
        offset, symbol_section = symbols[name]
        owners = [(out, start, length_in_map) for out, section, start, length_in_map, owner
                  in placements if (owner, section) == (obj, sec)]
        if len(owners) != 1 or owners[0] != (output, a - offset, length) or symbol_section != sec:
            raise ValueError(f'{name}: input definition and linked placement disagree')
        if kind == 'SDK data':
            if size:
                raise ValueError(f'{name}: archive data received runtime credit')
            continue
        if kind not in ('NOLOAD', 'file zeros') or size != length or offset or sec in relocs:
            raise ValueError(f'{name}: invalid zero-storage extent or relocation')
        if not (RETAIL_BSS_VRAM <= a < a + size <= RETAIL_BSS_END_VRAM):
            raise ValueError(f'{name}: outside the startup clear')
        if 'CONTENTS' in flags:
            with path.open('rb') as f:
                f.seek(file_offset)
                data = f.read(size)
            if len(data) != size or any(data):
                raise ValueError(f'{name}: input section contains initialized data')
        if kind == 'NOLOAD':
            out_size, _, out_flags = final_sections[output]
            if (output != sec or out_size != size or 'ALLOC' not in out_flags
                    or {'CONTENTS', 'LOAD'} & out_flags or a < RETAIL_TSIZE_END_VRAM):
                raise ValueError(f'{name}: output must reserve RAM without loadable file data')
            seen_noload.add(output)
        elif output != '.main':
            raise ValueError(f'{name}: expected file padding in .main')
        ranges.append((a, a + size, name))
        totals[kind] += size
    ranges.sort()
    for (_, end, first), (start, _, second) in zip(ranges, ranges[1:]):
        if end > start:
            raise ValueError(f'{first} overlaps {second}')
    if seen_noload != {s for s in final_sections if s.startswith('.runtime.')}:
        raise ValueError('unaccounted runtime output section')
    return len(rows), len(ranges), totals


if __name__ == '__main__':
    names, owners, totals = verify()
    print(f'{names} addresses verified, {owners} typed C owners, '
          f'{totals["NOLOAD"]:,} NOLOAD bytes + {totals["file zeros"]:,} file-zero bytes '
          f'= {sum(totals.values()):,} new runtime BSS bytes')
