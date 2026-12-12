"""Link OPM 17 SAMP.USA from shared source, SDK objects and the demo layout."""
import argparse
import csv
from hashlib import sha256
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile

import build_movie_overlay as movie
from audit_reference import relocation_value
from opm17_objects import shared_pieces

LAYOUT = movie.ROOT / "versions/opm17"
ORIGIN = 0x80018400
GP = 0x800A5F34
FILE_SIZE = 655360
DIGEST = "85eed4afbc87bbddbfc27a93fa4b942f52a40199c1bcc4f3abe46c65e7abd8e6"


def rows(name):
    with (LAYOUT / name).open() as f:
        return list(csv.DictReader(f))


def symbol_map(name):
    return {r["symbol"]: int(r["address"], 16) for r in rows(name)}


def file_offset(address):
    return 0x800 + address - ORIGIN


def movie_pieces(sdk, work):
    compiler = movie.compiler
    compiler.CC1PSX = compiler.compiler_path("4.4")
    asm = compiler.run_cc1psx(LAYOUT / "movie.c", ["-O2", "-G8"], work)
    obj = compiler.assemble_object(asm, ["-G8"], work)
    units = [movie.unit("player", obj.read_bytes(), {
        ".text": 0x80060468, ".data": 0x8008C26C, ".sdata": 0x800A6534,
    })]
    layouts = {r["member"]: r for r in rows("movie_sections.csv")}
    for row, content in movie.sdk_members(sdk):
        layout = layouts.pop(row["member"])
        bases = {k: int(v, 16) for k, v in layout.items() if k.startswith(".") and v}
        units.append(movie.unit(row["member"], content, bases, partial=True))
    if layouts:
        raise ValueError("unused movie section layouts")
    yield from linked_pieces(units, symbol_map("movie_symbols.csv"))


def pad_archive(sdk, work):
    # Sony distributed the 4.2.1 controller update alongside the base 4.2 SDK.
    with zipfile.ZipFile(sdk / "42PATCH/J421PD.ZIP") as bundle:
        archive = bundle.read("LIBPAD.LIB")
    if sha256(archive).hexdigest() != "eb41454b3678fdeee1065ff2c892882cdeadd1d04c9d8ad0c7a7c8ba41012fc4":
        raise ValueError("expected the PsyQ 4.2.1 LIBPAD archive")
    path = work / "LIBPAD.LIB"
    path.write_bytes(archive)
    return path


def pad_units(sdk, work):
    path = pad_archive(sdk, work)
    units = []
    for row in rows("pad_sections.csv"):
        name = row["member"]
        bases = {k: int(v, 16) for k, v in row.items() if k.startswith(".") and v}
        units.append(movie.unit(name, movie.read_member(path, name), bases))
    return units


def sdk_startup_pieces(sdk):
    # These two members carry eight-byte Sony version tags before their entries.
    units = []
    for archive, member, digest, layout in [
        ("LIBGTE", "MSC00", "e650ce424a26ddc63cb694fb46eb83ce700dfb8016e59c7d0ea48613493cff7c",
         {".text": 0x80066370, ".data": 0x8009dedc}),
        ("LIBAPI", "C114", "bd60e3e2d4f15a0c3b6a2b30c04fd0e3a0e49c0b33556287b780256d0e226dcf",
         {".text": 0x8006c5e0}),
    ]:
        content = movie.read_member(sdk / (archive + ".LIB"), member)
        if sha256(content).hexdigest() != digest:
            raise ValueError(f"expected 4.2 {archive}::{member}")
        units.append(movie.unit(member, content, layout))
    yield from linked_pieces(units, {"_patch_gte": 0x800681c0})


def linked_pieces(units, symbols, selected=None):
    symbols = dict(symbols)
    for obj in units:
        for i, offset, name in obj.exports:
            if i in obj.bases:
                symbols[name] = obj.bases[i] + offset
    for obj in units:
        for i, off, kind, expr in obj.patches:
            if i not in obj.bases or (selected is not None and (obj.name, obj.bases[i]) not in selected):
                continue
            address = relocation_value(expr, obj.imports, symbols, obj.bases)
            word, = struct.unpack_from("<I", obj.sections[i], off)
            if kind == 16:
                word = address
            elif kind == 74:
                word = word & 0xfc000000 | (address >> 2) & 0x3ffffff
            else:
                imm = {82: (address + 0x8000) >> 16, 84: address, 100: address - GP}[kind]
                if kind == 100 and not -32768 <= imm <= 32767:
                    raise ValueError(f"{obj.name}: small data outside GP range")
                word = word & 0xffff0000 | imm & 0xffff
            struct.pack_into("<I", obj.sections[i], off, word)
        for i, address in obj.bases.items():
            # File-backed initialized sections end at the startup BSS boundary.
            if address < 0x800A6540 and (selected is None or (obj.name, address) in selected):
                yield file_offset(address), bytes(obj.sections[i]), obj.name


def game_pieces(work):
    units, selected = [], set()
    layouts = {}
    for row in rows("game_sections.csv"):
        name, address = row["unit"], int(row["address"], 16)
        layouts.setdefault(name, {})[row["section"]] = address
        if int(row["emit"]):
            selected.add((name, address))
    for name, layout in layouts.items():
        flags = ["-O2", "-G8"]
        if name in ("cd_audio", "player_menu"):
            flags.append("-ffunction-sections")
        source = LAYOUT / "wait.c"
        if name != "wait":
            source = work / (name + ".c")
            shared = movie.ROOT / "src" / (name + ".c")
            source.write_text(f'#define TM3_OPM17\n#include "{shared}"\n')
        asm = movie.compiler.run_cc1psx(source, flags, work)
        lnk = movie.compiler.assemble_object(asm, ["-G8"], work)
        units.append(movie.unit(name, lnk.read_bytes(), layout, partial=True))
    yield from linked_pieces(units, symbol_map("game_symbols.csv"), selected)


def launch_pieces(work):
    obj, elf = work / "startup.o", work / "startup.elf"
    subprocess.run(["mipsel-linux-gnu-as", "-EL", "-mips1", "-no-pad-sections",
                    "-o", obj, LAYOUT / "startup.s"], check=True)
    subprocess.run(["mipsel-linux-gnu-ld", "-EL", "-T", LAYOUT / "startup.ld",
                    "-o", elf, obj], check=True)
    for section, address in [(".text", ORIGIN), (".data", 0x80072b70)]:
        dest = work / ("startup" + section)
        subprocess.run(["mipsel-linux-gnu-objcopy", "-O", "binary", "-j", section, elf, dest], check=True)
        yield file_offset(address), dest.read_bytes(), "launcher startup " + section

    compiler = movie.compiler
    compiler.CC1PSX = compiler.compiler_path("4.4")
    asm = compiler.run_cc1psx(LAYOUT / "launch_data.c", ["-O2", "-G8"], work)
    obj = movie.unit("launch_data", compiler.assemble_object(asm, ["-G8"], work).read_bytes(),
                     {".data": 0x8008a200, ".rdata": 0x800a4a58})
    if obj.patches:
        raise ValueError("unexpected relocation in launcher data")
    for i, address in obj.bases.items():
        yield file_offset(address), obj.sections[i], obj.name


def pieces(sdk, work):
    # Shared licensed PS-X header. The launcher enters directly at the load address.
    header = bytearray(Path("build/us10/scus_942.49").read_bytes()[:0x800])
    struct.pack_into("<I", header, 0x10, ORIGIN)
    struct.pack_into("<II", header, 0x18, ORIGIN, 0x8e800)
    yield 0, header, "PS-X header"
    yield from launch_pieces(work)
    yield from movie_pieces(sdk, work)
    yield from linked_pieces(pad_units(sdk, work), symbol_map("pad_symbols.csv"))
    yield from sdk_startup_pieces(sdk)
    yield from game_pieces(work)
    for addr, data, name in shared_pieces(rows("shared_sections.csv"), rows("shared_symbols.csv"), GP, work):
        yield file_offset(addr), data, name
    end = file_offset(ORIGIN + 0x8e800)
    yield file_offset(0x800A6540), bytes(end - file_offset(0x800A6540)), "zero BIOS load padding"
    yield end, bytes(FILE_SIZE - end), "zero disc-file padding"


def account(contributions):
    cursor = 0
    for start, data, name in sorted(contributions, key=lambda item: item[0]):
        if start < cursor or start + len(data) > FILE_SIZE or not data:
            raise ValueError(f"{name}: invalid or overlapping range at {start:#x}")
        if start > cursor:
            boundary = 16 if file_offset(0x80060cb0) <= cursor < file_offset(0x80072b70) else 4
            if start != (cursor + boundary - 1) // boundary * boundary:
                raise ValueError(f"unexplained gap {cursor:#x}..{start:#x}")
            yield cursor, start, f"{boundary}-byte alignment", bytes(start - cursor)
        yield start, start + len(data), name, data
        cursor = start + len(data)
    if cursor != FILE_SIZE:
        raise ValueError(f"incomplete image ending at {cursor:#x}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk-dir", type=Path, default=movie.ROOT / "build/tmp/rtl42src/LIB")
    parser.add_argument("--verify", type=Path, metavar="SAMP.USA")
    parser.add_argument("--output", type=Path, default=Path("build/opm17"))
    args = parser.parse_args()
    reference = args.verify.read_bytes() if args.verify else None
    if reference is not None and sha256(reference).hexdigest() != DIGEST:
        raise ValueError("expected OPM 17 SAMP.USA")
    args.output.mkdir(exist_ok=True, parents=True)
    image = bytearray()
    ranges = []
    with tempfile.TemporaryDirectory() as tmp:
        for lo, hi, name, data in account(pieces(args.sdk_dir, Path(tmp))):
            if reference is not None and data != reference[lo:hi]:
                raise ValueError(f"{name}: demo mismatch at file range {lo:#x}..{hi:#x}")
            ranges.append((hex(lo), hex(hi), hi-lo, name))
            image.extend(data)
    if sha256(image).hexdigest() != DIGEST:
        raise ValueError("rebuilt image hash differs from the OPM 17 disc hash")
    (args.output / "SAMP.USA").write_bytes(image)
    with (args.output / "ranges.csv").open("w") as ledger:
        writer = csv.writer(ledger, lineterminator="\n")
        writer.writerow(["file_start", "file_end_exclusive", "bytes", "contribution"])
        writer.writerows(ranges)
    print(f"MATCH {len(image):,} bytes, SHA-256 {DIGEST}")


if __name__ == "__main__":
    main()
