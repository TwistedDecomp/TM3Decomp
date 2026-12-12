"""Package a PsyQ LNK object for the project's GNU linker.

The only inputs are compiler output and its relocations. GNU MIPS REL stores
a relocation's constant addend in the section, while LNK stores it in the
relocation expression. Reject layouts and relocation types we cannot represent.
"""
import argparse
import struct
import tempfile
from pathlib import Path

import aspsx_oracle as oracle
from psyq_libmatch import parse_lnk

# Sizes a tentative small-data symbol may have and the alignment recorded for
# each. Eight-byte objects here are word pairs or halfword structs.
COMMON_ALIGNMENT = {2: 2, 4: 4, 8: 4}
# Bytes moved by each MIPS I load or store that may carry a GP displacement.
ACCESS_WIDTH = {0x20: 1, 0x24: 1, 0x28: 1, 0x21: 2, 0x25: 2, 0x29: 2, 0x23: 4, 0x2b: 4}


def order_rel_patches(patches):
    """Put loop-back HI16 records before the LO16 that supplies their low addend."""
    # A branch delay slot can reload the high half for the next iteration.
    # MIPS REL requires a following LO16, even when the instruction is earlier.
    # Match the entire LNK expression, including any field offset.
    last_low = {(sid, bytes(expr)): i for i, (sid, _, kind, expr) in enumerate(patches)
                if kind == 84}

    def position(entry):
        i, (sid, _, kind, expr) = entry
        if kind == 82:
            low = last_low.get((sid, bytes(expr)), i)
            return min(i, low), 0
        return i, 1

    for _, patch in sorted(enumerate(patches), key=position):
        yield patch


def as_elf(lnk, *, symbol_sizes=None, aliases=None, allow_multi_text_exports=False,
           allow_data_section=False, extra_data_symbols=None, extra_rodata_symbols=None):
    """Translate complete text sections (single-function by default, or multi-function
    when allow_multi_text_exports=True) and optional read-only, small, or regular data."""
    imports = {}
    commons = {}
    patches = []
    sections, names, exports, _, end = parse_lnk(lnk, 0, imports=imports, patches=patches, commons=commons)
    if end != len(lnk) or lnk[-1:] != b'\0':
        raise ValueError('incomplete LNK object')
    active = {sid: bytes(data) for sid, data in sections.items() if data}
    strings = bytearray(b'\0')
    symbols = bytearray(16)
    exported_at = {}
    indices = {}
    headers = [None]
    section_names = bytearray(b'\0')

    def add_section(name, data, kind, flags, link=0, info=0, alignment=4, stride=0):
        offset = len(section_names)
        section_names.extend(name.encode('ascii') + b'\0')
        headers.append((offset, data, kind, flags, link, info, alignment, stride))
        return len(headers) - 1

    def add_symbol(name, value, size, symbol_type, section):
        if name in indices:
            raise ValueError('duplicate object symbol')
        indices[name] = len(symbols) // 16
        symbols.extend(struct.pack('<IIIBBH', len(strings), value, size,
                                   0x10 | symbol_type, 0, section))
        strings.extend(name.encode('ascii') + b'\0')

    # Compiler switch tables and local data/small-data literals may have no
    # exported symbol. Their local ELF section symbols are the base for
    # references from function text.
    local_data_secs = ('.rdata', '.sdata', '.data') if allow_data_section else ('.rdata', '.sdata')
    for index, sid in enumerate(active, 1):
        if names[sid] in local_data_secs:
            key = ('section', sid)
            indices[key] = len(symbols) // 16
            symbols.extend(struct.pack('<IIIBBH', 0, 0, 0, 3, 0, index))
    first_global = len(symbols) // 16

    text_len = sum(len(data) for sid, data in active.items() if names[sid] == '.text')
    payloads = {}
    for sid, data in active.items():
        section = names[sid]
        members = [(offset, name) for sec, offset, name in exports if sec == sid]
        if section == '.sdata':
            flags, symbol_type, size = 0x10000003, 1, 0
        elif section == '.rdata':
            section = '.rodata'
            flags, symbol_type, size = 2, 1, 0
        elif allow_data_section and section == '.data':
            flags, symbol_type, size = 3, 1, 0
        elif (len(members) == 1 and members[0][0] == 0 and len(data) % 4 == 0
              and (section == '.text' or section == '.' + members[0][1])):
            flags, symbol_type, size = 6, 2, len(data)
        elif (allow_multi_text_exports and section == '.text' and len(members) > 1
              and len(data) % 4 == 0 and symbol_sizes):
            ordered = sorted(members)
            if ordered[0][0] != 0 or any(off % 4 for off, _ in ordered):
                raise ValueError('unaligned multi-function .text exports')
            cursor = 0
            for off, name in ordered:
                if off < cursor or name not in symbol_sizes:
                    raise ValueError('overlapping or unsized multi-function .text export')
                sym_sz = symbol_sizes[name]
                if sym_sz <= 0 or sym_sz % 4 or off + sym_sz > len(data):
                    raise ValueError('invalid multi-function .text export size')
                cursor = off + sym_sz
            flags, symbol_type, size = 6, 2, 0
        else:
            raise ValueError('unexpected initialized LNK section')
        payload = bytearray(data)
        index = add_section(section, payload, 1, flags)
        payloads[sid] = index, payload
        for offset, name in members:
            if not 0 <= offset < len(data) or (sid, offset) in exported_at:
                raise ValueError('invalid exported symbol offset')
            exported_at[sid, offset] = name
            sym_size = size
            if symbol_sizes and name in symbol_sizes:
                sym_size = symbol_sizes[name]
                if not 0 < sym_size <= len(data) - offset:
                    raise ValueError('invalid exported symbol size')
            add_symbol(name, offset, sym_size, symbol_type, index)
            for alias_name, target_name in (aliases or ()):
                if target_name == name and alias_name != name:
                    add_symbol(alias_name, offset, sym_size, symbol_type, index)
        if allow_data_section and section == '.data' and extra_data_symbols:
            for offset, name in extra_data_symbols:
                if not 0 <= offset < len(data):
                    raise ValueError('invalid extra data symbol offset')
                if name not in indices:
                    add_symbol(name, offset, 0, 1, index)
        if section == '.rodata' and extra_rodata_symbols:
            for offset, name in extra_rodata_symbols:
                if not 0 <= offset < len(data):
                    raise ValueError('invalid extra rodata symbol offset')
                if name not in indices:
                    add_symbol(name, offset, 0, 1, index)
    if not any(headers[index][3] & 4 for index, _ in payloads.values()):
        raise ValueError('missing function text')
    for name in sorted(set(imports.values())):
        add_symbol(name, 0, 0, 0, 0)

    # A tentative object in small BSS can be satisfied by a strong definition
    # in another object. Keep the size the compiler gave it; the alignment is
    # the natural one for that size, capped at a word. The size describes the
    # symbol. The width of an instruction that reaches it is checked apart,
    # where the relocation is translated.
    common_sizes = {}
    for symid, (name, sid, size) in commons.items():
        if names[sid] != '.sbss' or size not in COMMON_ALIGNMENT:
            raise ValueError('unsupported uninitialized symbol layout')
        add_symbol(name, COMMON_ALIGNMENT[size], size, 1, 0xfff2)  # SHN_COMMON
        imports[symid] = name
        common_sizes[symid] = size

    def check_common_access(symid, word, addend):
        """A GP-relative load or store must stay inside the tentative symbol."""
        if symid not in common_sizes:
            return
        width = ACCESS_WIDTH.get(word >> 26)
        if (width is None or ((word >> 21) & 31) != 28
                or addend + width > common_sizes[symid]):
            raise ValueError('access outside tentative small-data symbol')

    rels = {}
    reloc_types = {16: 2, 74: 4, 82: 5, 84: 6, 100: 7}
    for sid, pos, kind, expr in order_rel_patches(patches):
        if sid not in payloads or kind not in reloc_types:
            raise ValueError('unsupported named-section relocation')
        _, payload = payloads[sid]
        if pos % 4 or pos + 4 > len(payload):
            raise ValueError('invalid relocation range')
        if kind == 16 and names[sid] not in ('.sdata', '.rdata'):
            raise ValueError('unsupported absolute data pointer relocation')
        if len(expr) == 3 and expr[0] == 2:
            if kind == 16 and any(payload[pos:pos + 4]):
                raise ValueError('unsupported absolute data pointer relocation')
            symid = int.from_bytes(expr[1:], 'little')
            name = imports[symid]
            if kind == 100:
                check_common_access(symid, struct.unpack_from('<I', payload, pos)[0], 0)
        elif (kind == 100 and len(expr) == 9 and expr[:2] == bytes([44, 0]) and expr[6] == 2
              and int.from_bytes(expr[7:9], 'little') in common_sizes):
            # A member of a tentative small-data object: symbol plus a constant.
            # The compiler's instruction is kept; only its empty displacement
            # field receives the REL addend.
            symid = int.from_bytes(expr[7:9], 'little')
            addend = int.from_bytes(expr[2:6], 'little')
            name = imports[symid]
            word, = struct.unpack_from('<I', payload, pos)
            if word & 0xffff:
                raise ValueError('nonzero GP-relative relocation field')
            check_common_access(symid, word, addend)
            struct.pack_into('<H', payload, pos, addend)
        elif (kind in (82, 84) and len(expr) == 9 and expr[0] in (44, 46) and expr[1] == 0
              and expr[6] == 2):
            # LNK keeps the constant outside the instruction. MIPS REL splits
            # it across the signed low half and carry-adjusted high half.
            # Archive objects may already hold the LO16 addend in the low half.
            addend = int.from_bytes(expr[2:6], 'little')
            if expr[0] == 46:
                addend = -addend
            name = imports[int.from_bytes(expr[7:9], 'little')]
            word, = struct.unpack_from('<I', payload, pos)
            half = ((addend + 0x8000) >> 16 if kind == 82 else addend) & 0xffff
            imm = word & 0xffff
            if imm not in (0, half):
                raise ValueError('nonzero HI16/LO16 relocation field')
            struct.pack_into('<I', payload, pos, (word & ~0xffff) | half)
        elif len(expr) == 3 and expr[0] == 4:
            target = int.from_bytes(expr[1:3], 'little')
            if kind in (82, 84) and target in active and names[target] in local_data_secs:
                name = ('section', target)
                word, = struct.unpack_from('<I', payload, pos)
                imm = word & 0xffff
                if names[target] in ('.data', '.rdata') and kind == 84:
                    # Sony LNK2 archive objects may leave .text size in the LO16 field
                    # because PSYLINK overwrites the low 16 bits; MIPS REL adds it.
                    if imm not in (0, text_len & 0xffff):
                        raise ValueError('unexpected local section LO16 relocation field')
                    struct.pack_into('<H', payload, pos, 0)
                elif imm:
                    raise ValueError('nonzero local section relocation field')
            else:
                raise ValueError('unrepresentable local relocation')
        elif (len(expr) == 9 and expr[0] == 44 and (
              (expr[1] == 4 and expr[4] == 0) or (expr[1] == 0 and expr[6] == 4))):
            if expr[1] == 4:
                target = int.from_bytes(expr[2:4], 'little')
                offset = int.from_bytes(expr[5:9], 'little')
            else:
                offset = int.from_bytes(expr[2:6], 'little')
                target = int.from_bytes(expr[7:9], 'little')
            if (kind in (82, 84) and target in active and names[target] in local_data_secs
                    and offset < len(active[target])):
                name = ('section', target)
                word, = struct.unpack_from('<I', payload, pos)
                imm = word & 0xffff
                if names[target] in ('.data', '.rdata') and kind == 84:
                    if imm not in (0, (text_len + offset) & 0xffff):
                        raise ValueError('unexpected local section+offset LO16 relocation field')
                elif imm:
                    raise ValueError('nonzero read-only data relocation field')
                half = (offset + 0x8000) >> 16 if kind == 82 else offset
                struct.pack_into('<H', payload, pos, half & 0xffff)
            elif (kind == 16 and names[sid] == '.rdata' and target in active
                  and names[target] == '.text' and offset < len(active[target]) and offset % 4 == 0):
                existing, = struct.unpack_from('<I', payload, pos)
                if existing not in (0, offset):
                    raise ValueError('unsupported absolute data pointer relocation')
                name = exported_at[target, 0]
                struct.pack_into('<I', payload, pos, offset)
            elif (target, offset) in exported_at:
                if kind == 16 and any(payload[pos:pos + 4]):
                    raise ValueError('unsupported absolute data pointer relocation')
                name = exported_at[target, offset]
            elif (kind == 100 and target in active and names[target] == '.sdata'
                  and offset < len(active[target])):
                # A member of a small-data struct can lie between exported
                # symbols. Express its section offset as symbol + REL addend.
                preceding = [base for sec, base in exported_at if sec == target and base < offset]
                if not preceding:
                    raise ValueError('missing small-data relocation base')
                base = max(preceding)
                name = exported_at[target, base]
                addend = offset - base
                word, = struct.unpack_from('<I', payload, pos)
                if (word & 0xffff or ((word >> 21) & 31) != 28 or addend > 0x7fff
                        or word >> 26 not in (0x20, 0x21, 0x23, 0x24, 0x25, 0x28, 0x29, 0x2b)):
                    raise ValueError('invalid GP-relative member relocation')
                struct.pack_into('<H', payload, pos, addend)
            elif kind == 74 and target == sid and offset < len(payload) and offset % 4 == 0:
                # MIPS REL encodes a local jump addend in units of four bytes.
                # Sony LNK2 archive objects may already carry (offset >> 2) in
                # the low 26 bits while compiler output leaves them zero.
                name = exported_at[target, 0]
                word, = struct.unpack_from('<I', payload, pos)
                opcode = word & ~0x03ffffff
                addend = word & 0x03ffffff
                if opcode not in (0x08000000, 0x0c000000) or addend not in (0, offset >> 2):
                    raise ValueError('invalid jump addend')
                struct.pack_into('<I', payload, pos, opcode | (offset >> 2))
            else:
                raise ValueError('unrepresentable local relocation')
        else:
            raise ValueError('unsupported named-section relocation expression')
        rels.setdefault(sid, bytearray()).extend(
            struct.pack('<II', pos, indices[name] << 8 | reloc_types[kind]))

    symtab = len(headers) + len(rels)
    for sid, records in rels.items():
        rel_name = '.rodata' if names[sid] == '.rdata' else names[sid]
        add_section('.rel' + rel_name, records, 9, 0, symtab, payloads[sid][0], stride=8)
    add_section('.symtab', symbols, 2, 0, symtab + 1, first_global, stride=16)
    add_section('.strtab', strings, 3, 0, alignment=1)
    shstr = add_section('.shstrtab', section_names, 3, 0, alignment=1)
    elf = bytearray(52)
    shdrs = bytearray(40)
    for offset, data, kind, flags, link, info, align, stride in headers[1:]:
        elf.extend(bytes(-len(elf) % align))
        shdrs.extend(struct.pack('<10I', offset, kind, flags, 0, len(elf),
                                 len(data), link, info, align, stride))
        elf.extend(data)
    elf.extend(bytes(-len(elf) % 4))
    struct.pack_into('<16sHHIIIIIHHHHHH', elf, 0, b'\x7fELF\x01\x01\x01' + bytes(9),
                     1, 8, 1, 0, 0, len(elf), 0x1000, 52, 0, 0, 40, len(headers), shstr)
    return elf + shdrs


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('assembly', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('-0', dest='short_division', action='store_true',
                        help='use Sony ASPSX short division expansion')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        flags = ['-G8', '-0'] if args.short_division else ['-G8']
        obj = oracle.assemble_object(args.assembly, flags, Path(tmp))
        args.output.write_bytes(as_elf(obj.read_bytes()))
