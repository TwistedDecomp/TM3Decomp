"""Read the shared MIPS ELF32 contributions and apply their OPM resident placements."""
from dataclasses import dataclass
from functools import lru_cache
from pathlib import Path
import re
import struct

from aspsx_oracle import assemble_object
from psyq_text_object import as_elf

WORD = struct.Struct("<I")


def signed16(value):
    return ((value & 65535) ^ 32768) - 32768


@dataclass
class Section:
    data: bytes
    # Each entry gives offset, ELF relocation type, target name and symbol offset.
    relocs: list
    executable: bool
    exports: dict


@lru_cache(None)
def sections(path, data=None):
    if data is None:
        data = Path(path).read_bytes()
    if data[:6] != b"\x7fELF\x01\x01" or data[18:20] != b"\x08\x00":
        raise ValueError(f"{path}: expected little-endian MIPS ELF32")
    offset, = WORD.unpack_from(data, 32)
    stride, count, names = struct.unpack_from("<HHH", data, 46)
    headers = [struct.unpack_from("<10I", data, offset + i * stride) for i in range(count)]

    def contents(i):
        pos, size = headers[i][4:6]
        return data[pos:pos + size]

    def string(table, at):
        return table[at:table.index(0, at)].decode()

    names = [string(contents(names), h[0]) for h in headers]
    output = {name: Section(contents(i), [], bool(headers[i][2] & 4), {}) for i, name in enumerate(names)
              if headers[i][1] == 1 and headers[i][2] & 2}
    for i, h in enumerate(headers):
        if h[1] == 2:
            strings = contents(h[6])
            for name, value, _, info, _, index in struct.iter_unpack("<IIIBBH", contents(i)):
                if info >> 4 == 1 and index < len(names) and names[index] in output:
                    output[names[index]].exports[string(strings, name)] = value
        if h[1] != 9 or names[h[7]] not in output:
            continue
        section = output[names[h[7]]]
        symbols = contents(h[6])
        strings = contents(headers[h[6]][6])
        for site, info in struct.iter_unpack("<II", contents(i)):
            name, value, _, _, _, index = struct.unpack_from("<IIIBBH", symbols, (info >> 8) * 16)
            if index == 0 or index == 0xfff2:  # External or tentative common.
                target, value = string(strings, name), 0
            elif 0 < index < len(names):
                target = path + ":" + names[index]
            else:
                target = string(strings, name)
            section.relocs.append((site, info & 255, target, value))
    return output


def inputs():
    """Read both one- and two-line input contributions in GNU ld's map."""
    pattern = r"^ (\.[\w.]+)\s+(0x[\da-f]+)\s+(0x[\da-f]+) (build/[\w./-]+\.o)$"
    text = Path("build/us10/scus_942.49.map").read_text()
    for name, addr, size, path in re.findall(pattern, text, re.M):
        if int(addr, 16) >= 0x80010000 and int(size, 16):
            yield path, name, int(addr, 16), int(size, 16)


def addends(section):
    # MIPS REL stores a HI16's low addend in the following matching LO16.
    lows = {}
    for site, kind, symbol, offset in reversed(section.relocs):
        word, = WORD.unpack_from(section.data, site)
        if kind == 6:
            lows[symbol] = signed16(word)
        if kind == 5:
            if symbol not in lows:
                # In rebaseTileMap and loadBattleAssets the back edge executes
                # a HI16 in its delay slot, then reaches the earlier LO16.
                preceding = {signed16(WORD.unpack_from(section.data, at)[0])
                             for at, code, target, _ in section.relocs
                             if at < site and code == 6 and target == symbol}
                if preceding != {0}:
                    raise ValueError(f"unpaired HI16 for {symbol}")
            addend = (word << 16) + lows.get(symbol, 0)
        elif kind == 4:
            addend = (word & 0x3ffffff) << 2
        elif kind in (6, 7):
            addend = signed16(word)
        elif kind == 2:
            addend = word
        else:
            raise ValueError(f"unsupported MIPS relocation {kind}")
        yield site, kind, symbol, offset + addend


def link(section, symbols, gp):
    data = bytearray(section.data)
    for site, kind, symbol, addend in addends(section):
        target = (symbols[symbol] + addend) & 0xffffffff
        word, = WORD.unpack_from(data, site)
        if kind == 2:
            word = target
        elif kind == 4:
            word = word & 0xfc000000 | (target >> 2) & 0x3ffffff
        else:
            value = {5: (target + 0x8000) >> 16, 6: target, 7: target - gp}[kind]
            if kind == 7 and not -32768 <= value <= 32767:
                raise ValueError(f"{symbol}: GP offset out of range")
            word = word & 0xffff0000 | value & 0xffff
        WORD.pack_into(data, site, word)
    return bytes(data)


def shared_pieces(placements, symbol_rows, gp, work):
    symbols = {r["symbol"]: int(r["address"], 16) for r in symbol_rows}
    objects = {}
    for path in sorted({r["object"] for r in placements}):
        if path.startswith("build/opm17/checked/"):
            # Retail uses ASPSX -0 to omit the division checks in these C units.
            asm = Path("build/src") / Path(path).with_suffix(".s").name
            lnk = assemble_object(asm, ["-G8"], work)
            data = as_elf(lnk.read_bytes(), allow_multi_text_exports=True, allow_data_section=True)
            objects[path] = sections(path, bytes(data))
        else:
            objects[path] = sections(path)
    for r in placements:
        path, name, address = r["object"], r["section"], int(r["address"], 16)
        definitions = {symbol: address + value for symbol, value in objects[path][name].exports.items()}
        definitions[path + ":" + name] = address
        for symbol, value in definitions.items():
            if symbols.setdefault(symbol, value) != value:
                raise ValueError(f"conflicting placements for {symbol}")
    for r in placements:
        path, name = r["object"], r["section"]
        data = link(objects[path][name], symbols, gp)
        if len(data) != int(r["bytes"]):
            raise ValueError(f"{path}:{name} size differs")
        yield int(r["address"], 16), data, f"{path}:{name}"
