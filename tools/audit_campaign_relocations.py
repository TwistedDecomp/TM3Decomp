"""Resolve initialized-object REL addends and check every linked word in the campaign."""
import collections
import csv
import re
import struct
import subprocess

import data_byte_audit


ROOT = data_byte_audit.ROOT


def verify_ranges(ranges):
    image = (ROOT / 'SCUS_942.49').read_bytes()
    symbols = subprocess.check_output(['mipsel-linux-gnu-nm', '-n', 'build/scus_942.49.elf'],
                                      cwd=ROOT, text=True)
    values = {name: int(addr, 16) for addr, name in
              re.findall(r'^(\w+) [A-Za-z] (\S+)$', symbols, re.M)}
    sections = data_byte_audit.parse_map_entries(data_byte_audit.MAP_PATH.read_text())
    origins = {(obj, sec): addr for _, sec, addr, size, obj in sections}
    owners = collections.defaultdict(set)
    for _, sec, addr, size, obj in sections:
        if obj != '*fill*' and any(addr < hi and lo < addr + size for lo, hi in ranges):
            owners[obj].add(sec)

    sites = set()
    for obj, selected in owners.items():
        listing = subprocess.check_output(['mipsel-linux-gnu-objdump', '-rh', obj], cwd=ROOT, text=True)
        offsets = {s: int(f, 16) for s, f in re.findall(
            r'^\s*\d+ (\S+)\s+\w+\s+\w+\s+\w+\s+(\w+)\s+2\*\*', listing, re.M)}
        raw = (ROOT / obj).read_bytes()
        for section, records in re.findall(r'RELOCATION RECORDS FOR \[(.+?)\]:\n(.*?)(?=\n\n|\Z)',
                                           listing, re.S):
            if section not in selected:
                continue
            for line in records.splitlines()[1:]:
                off, kind, target = line.split()
                index = int(off, 16)
                addr = origins[obj, section] + index
                if not any(lo <= addr < hi for lo, hi in ranges):
                    continue
                if kind != 'R_MIPS_32' or addr in sites or addr % 4:
                    raise ValueError(f'{obj} at {addr:#x}: {kind} or invalid site')
                base = origins[obj, target] if (obj, target) in origins else values[target]
                addend, = struct.unpack_from('<I', raw, offsets[section] + index)
                expected, = struct.unpack_from('<I', image, data_byte_audit.vram_to_rom(addr))
                if (base + addend) & 0xffffffff != expected:
                    raise ValueError(f'{obj} at {addr:#x}: {target}+{addend:#x} != {expected:#x}')
                sites.add(addr)
    # Detect numeric initializers that could have bypassed relocation checks.
    candidates = []
    for lo, hi in ranges:
        for addr in range((lo + 3) & ~3, hi - 3, 4):
            word, = struct.unpack_from('<I', image, data_byte_audit.vram_to_rom(addr))
            if 0x80010000 <= word <= data_byte_audit.RETAIL_BSS_END_VRAM and addr not in sites:
                candidates.append((hex(addr), hex(word)))
    if candidates:
        raise ValueError(f'address-valued words without relocations: {candidates}')
    return sites


def verify():
    with (ROOT / 'docs/initialized_data_campaign.csv').open() as file:
        ranges = [(int(r['original_start'], 16), int(r['original_end'], 16))
                  for r in csv.DictReader(file)]
    sites = verify_ranges(ranges)
    print(f'{len(sites)} distinct R_MIPS_32 sites resolve to their retail words in {len(ranges)} ranges.')


if __name__ == '__main__':
    verify()
