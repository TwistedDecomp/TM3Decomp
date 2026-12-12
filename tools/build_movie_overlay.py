#!/usr/bin/env python3
"""Build the Rev 1 movie module from player C and hash-pinned PsyQ objects."""
import argparse
import csv
from collections import defaultdict
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
import struct
import tempfile

import aspsx_oracle as compiler
from audit_reference import expression_symbols, relocation_value
from psyq_libmatch import parse_lnk
from verify_sdk_text import read_member

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "overlays/movie"
BODY_SIZE = 0x136EC
RETAIL_HASH = "d18f8fc163973e24993c7a7f687e5f17dabe6568baf08dda77284eac16940aff"
WORD = struct.Struct("<I")
KIND = {16: 0, 82: 1, 84: 2, 74: 3}


def rows(file):
    with (SOURCE / file).open() as stream:
        return list(csv.DictReader(stream))


@dataclass
class Unit:
    name: str
    sections: dict
    bases: dict
    imports: dict
    patches: list
    exports: list
    commons: dict


def unit(name, obj, layout, *, partial=False):
    imports, patches, commons = {}, [], {}
    sections, names, exports, _, end = parse_lnk(obj, 0, imports=imports, patches=patches, commons=commons)
    available = {names[i] for i, data in sections.items() if data}
    if end != len(obj) or set(layout) - available or (not partial and set(layout) != available):
        raise ValueError(f"{name}: incomplete object or section layout")
    bases = {i: layout[n] for i, n in names.items() if n in layout}
    imports.update({i: sym for i, (sym, _, _) in commons.items()})
    return Unit(name, sections, bases, imports, patches, exports, commons)


def sdk_members(sdk_dir):
    for row in rows("sdk.csv"):
        archive = sdk_dir / (row["archive"] + ".LIB")
        obj = read_member(archive, row["member"])
        if sha256(obj).hexdigest() != row["sha256"]:
            raise ValueError(f"{archive}::{row['member']}: SDK object hash differs")
        yield row, obj


def read_units(sdk_dir, work):
    compiler.CC1PSX = compiler.compiler_path("4.4")
    units = []
    for name, layout in [("player", {".text": 0}), ("streams", {".data": 0x2298}), ("state", {})]:
        asm = compiler.run_cc1psx(SOURCE / (name + ".c"), ["-O2", "-G0"], work)
        obj = compiler.assemble_object(asm, [], work)
        units.append(unit(name, obj.read_bytes(), layout))
    for row, obj in sdk_members(sdk_dir):
        layout = {k: int(v, 16) for k, v in row.items() if k.startswith(".") and v}
        units.append(unit(row["member"], obj, layout))
    return units


def layout_image(units):
    symbols = {r["name"]: int(r["address"], 16) for r in rows("resident.csv")}
    commons = {r["name"]: int(r["offset"], 16) for r in rows("commons.csv")}
    pieces = []
    for obj in units:
        for i, address in obj.bases.items():
            pieces.append((address, obj.sections[i], obj.name))
        for section, offset, name in obj.exports:
            if section in obj.bases:
                symbols[name] = obj.bases[section] + offset
        for name, _, size in obj.commons.values():
            address = commons.pop(name)
            pieces.append((address, bytes(size), name))
            symbols[name] = address
    if commons:
        raise ValueError(f"unused common symbols: {sorted(commons)}")

    # These three intervals have no established input object.
    pieces.extend([(0x13584, WORD.pack(0x70040000), "unidentified word"),
                   (0x13590, bytes(8), "unidentified zero range"),
                   (0x135E8, bytes(112), "unidentified zero range")])
    # PSYLINK starts the CDROM member's BSS at an eight-byte boundary.
    # Its two-byte Stsector_offset is followed by a four-byte common.
    alignment_before = {"Stframe_no": 8, "StRgb24": 4}
    image = bytearray()
    for address, data, name in sorted(pieces, key=lambda piece: piece[0]):
        if name in alignment_before:
            image.extend(bytes(-len(image) % alignment_before[name]))
        if len(image) != address:
            raise ValueError(f"{name}: expected section start {len(image):#x}, got {address:#x}")
        image.extend(data)
    if len(image) != BODY_SIZE:
        raise ValueError(f"unexpected end of module body {len(image):#x}")
    return image, symbols


def link(units, base=None):
    """Emit the disk form or directly link the LNK expressions for a runtime base."""
    image, symbols = layout_image(units)
    records = {}
    for obj in units:
        for section, offset, code, expr in obj.patches:
            site = obj.bases[section] + offset
            target = relocation_value(expr, obj.imports, symbols, obj.bases)
            local = target < BODY_SIZE
            if not local and target < 0x80000000:
                raise ValueError(f"{obj.name}: unmapped target {target:#x}")
            address = target + (base or 0) if local else target
            word, = WORD.unpack_from(image, site)
            kind = KIND[code]
            if local:
                if site in records:
                    raise ValueError(f"duplicate fixup at {site:#x}")
                records[site] = (kind, target)
            if kind == 0:
                word = address
            elif kind == 3:
                word = (word & 0xFC000000) | ((address >> 2) & 0x03FFFFFF)
            else:
                immediate = address
                if kind == 1:
                    immediate = 0 if local and base is None else (address + 0x8000) >> 16
                word = (word & 0xFFFF0000) | (immediate & 0xFFFF)
            WORD.pack_into(image, site, word)
    trailer = bytearray()
    # Preserve LNK patch order, including delay-slot operands emitted before jumps.
    for site, (kind, target) in records.items():
        trailer.extend(WORD.pack(site | kind))
        if kind == 1:
            trailer.extend(WORD.pack(target))
    trailer.extend(WORD.pack(0xFFFFFFFF))
    return struct.pack("<II", 8, 8 + len(image)) + image + trailer


def check_resident_sites(units):
    expected = rows("resident.csv")
    imports = {r["name"] for r in expected}
    sites = defaultdict(list)
    for obj in units:
        for section, offset, code, expr in obj.patches:
            for ident in expression_symbols(expr):
                name = obj.imports[ident]
                if name in imports:
                    sites[name].append((obj.bases[section] + offset, code))
    for row in expected:
        found = sites[row["name"]]
        if sorted(site for site, _ in found) != sorted(int(s, 16) for s in row["sites"].split()):
            raise ValueError(f"{row['name']}: resident reference inventory differs")
        types = {code for _, code in found}
        wanted = {74} if row["kind"] == "resident function" else {82, 84}
        if types != wanted:
            raise ValueError(f"{row['name']}: incorrect resident reference type")


def verify(units, disk, reference):
    from test_gte_scale_boundaries import MipsGteVM

    retail = reference.read_bytes()
    if sha256(retail).hexdigest() != RETAIL_HASH:
        raise ValueError("expected the Rev 1 movie module")
    if disk != retail:
        mismatch = next((i for i, (a, b) in enumerate(zip(disk, retail)) if a != b), min(len(disk), len(retail)))
        raise ValueError(f"first retail difference at file offset {mismatch:#x}, built size {len(disk)}")
    check_resident_sites(units)
    resident = (ROOT / "SCUS_942.49").read_bytes()
    if sha256(resident).hexdigest() != "c3318fde2878ff86f91030f99a2c89119f35c538c90e2e0694460380fd04a29f":
        raise ValueError("expected the Rev 1 resident executable")
    entry, relocations = struct.unpack_from("<II", disk)
    for base in (0x800D8CD0, 0x80107FFC, 0x80118000):
        vm = MipsGteVM(resident)
        image = base - entry
        pos = image - 0x80000000
        vm.mem[pos:pos + len(disk)] = disk
        vm.call(0x80056448, base, image + relocations)
        if vm.mem[pos:pos + len(disk)] != link(units, base):
            raise ValueError(f"resident relocation differs from direct LNK link at {base:#x}")
    print(f"MATCH {len(disk):,} file bytes and all relocation sites at three load addresses")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk-dir", type=Path, default=ROOT / "build/tmp/rtl42src/LIB")
    parser.add_argument("--output", type=Path, default=ROOT / "build/movie/MOVIE_R.MOD")
    parser.add_argument("--verify", type=Path, metavar="RETAIL_MODULE")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="tm3-movie-") as tmp:
        work = Path(tmp)
        units = read_units(args.sdk_dir, work)
        disk = link(units)
        if args.verify:
            verify(units, disk, args.verify)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_bytes(disk)


if __name__ == "__main__":
    main()
