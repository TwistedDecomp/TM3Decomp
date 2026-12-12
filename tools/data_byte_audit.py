#!/usr/bin/env python3
"""Reconcile all 655,360 on-disk bytes of SCUS_942.49 against linker map, ELF, and splat YAML.

Tracks on-disk executable bytes separately from the completed 1,231/1,231 function
milestone and tracks runtime-only BSS/SBSS memory separately from on-disk bytes.
Fails closed on any gap, overlap, unresolved byte, or mismatch against retail/ELF.
"""

import argparse
import csv
import re
import struct
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RETAIL_BIN = ROOT / "SCUS_942.49"
BUILT_BIN = ROOT / "build" / "scus_942.49"
ELF_PATH = ROOT / "build" / "scus_942.49.elf"
MAP_PATH = ROOT / "build" / "scus_942.49.map"
YAML_PATH = ROOT / "config" / "scus_942.49.yaml"
REF_AUDIT = ROOT / "docs" / "reference_audit.csv"
OPEN_INV = ROOT / "docs" / "open_function_inventory.csv"
DEFAULT_CSV = ROOT / "docs" / "data_byte_baseline.csv"

EXPECTED_FILE_SIZE = 0xA0000  # 655,360 bytes
HEADER_SIZE = 0x800           # 2,048 bytes
LOAD_VRAM = 0x80010000

# Original retail section boundaries recorded in SNMAIN.OBJ .data (0x80087B1C..0x80087B30)
# and __SN_ENTRY_POINT (tools/extract_startup.py):
RETAIL_TEXT_VRAM = 0x80010000
RETAIL_DATA_VRAM = 0x80067514
RETAIL_RDATA_VRAM = 0x80087C7C
RETAIL_SDATA_VRAM = 0x800894C0
RETAIL_SBSS_VRAM = 0x80089AB8
RETAIL_BSS_VRAM = 0x80089D08
RETAIL_TSIZE_END_VRAM = 0x8008A000
RETAIL_BSS_END_VRAM = 0x800D8CC8


def vram_to_rom(vram):
    return (vram - LOAD_VRAM) + HEADER_SIZE


def rom_to_vram(rom_off):
    return LOAD_VRAM + (rom_off - HEADER_SIZE)


def read_retail_metadata(rom_bytes):
    if len(rom_bytes) != EXPECTED_FILE_SIZE:
        raise ValueError(f"Expected {EXPECTED_FILE_SIZE} bytes, got {len(rom_bytes)}")
    if rom_bytes[:8] != b"PS-X EXE":
        raise ValueError("Missing PS-X EXE magic")
    pc0, gp0, t_addr, t_size, d_addr, d_size, b_addr, b_size, s_addr, s_size = struct.unpack_from(
        "<10I", rom_bytes, 0x10
    )

    def r32(vram):
        return struct.unpack_from("<I", rom_bytes, vram_to_rom(vram))[0]

    sn_text = r32(0x80087B1C)
    sn_textlen = r32(0x80087B20)
    sn_data = r32(0x80087B24)
    sn_datalen = r32(0x80087B28)
    sn_bss = r32(0x80087B2C)
    sn_bsslen = r32(0x80087B30)

    if (t_addr, t_size) != (LOAD_VRAM, 0x7A000):
        raise ValueError(f"Unexpected PS-X EXE t_addr/t_size: {t_addr:#x}/{t_size:#x}")
    if (sn_text, sn_text + sn_textlen) != (RETAIL_TEXT_VRAM, RETAIL_DATA_VRAM):
        raise ValueError("SNMAIN __text/__textlen mismatch")
    if (sn_data, sn_data + sn_datalen) != (RETAIL_DATA_VRAM, RETAIL_RDATA_VRAM):
        raise ValueError("SNMAIN __data/__datalen mismatch")
    if (sn_bss, sn_bss + sn_bsslen) != (RETAIL_BSS_VRAM, RETAIL_BSS_END_VRAM):
        raise ValueError("SNMAIN __bss/__bsslen mismatch")

    return {
        "pc0": pc0,
        "t_addr": t_addr,
        "t_size": t_size,
        "t_end_vram": t_addr + t_size,
        "t_end_rom": HEADER_SIZE + t_size,
        "text_vram": sn_text,
        "text_len": sn_textlen,
        "data_vram": sn_data,
        "data_len": sn_datalen,
        "rdata_vram": RETAIL_RDATA_VRAM,
        "rdata_len": RETAIL_SDATA_VRAM - RETAIL_RDATA_VRAM,
        "sdata_vram": RETAIL_SDATA_VRAM,
        "sdata_len": RETAIL_SBSS_VRAM - RETAIL_SDATA_VRAM,
        "sbss_vram": RETAIL_SBSS_VRAM,
        "sbss_len": RETAIL_BSS_VRAM - RETAIL_SBSS_VRAM,
        "bss_vram": sn_bss,
        "bss_len": sn_bsslen,
        "total_runtime_bss": (sn_bss + sn_bsslen) - RETAIL_SBSS_VRAM,
        "loaded_zero_pad_len": RETAIL_TSIZE_END_VRAM - RETAIL_BSS_VRAM,
        "post_tsize_pad_len": EXPECTED_FILE_SIZE - (HEADER_SIZE + t_size),
    }


def verify_elf_sections(elf_path):
    out = subprocess.run(
        ["mipsel-linux-gnu-readelf", "-S", "-W", str(elf_path)],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    found = {}
    for m in re.finditer(
        r"\[\s*\d+\]\s+(\.\S+)\s+PROGBITS\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)",
        out,
    ):
        found[m.group(1)] = (int(m.group(2), 16), int(m.group(4), 16))
    if found.get(".header") != (0x0, HEADER_SIZE):
        raise ValueError(f"ELF .header mismatch: {found.get('.header')}")
    if found.get(".main") != (LOAD_VRAM, EXPECTED_FILE_SIZE - HEADER_SIZE):
        raise ValueError(f"ELF .main mismatch: {found.get('.main')}")
    return found


def parse_map_entries(map_text, *, include_runtime=False):
    start = map_text.find("Linker script and memory map")
    if start < 0:
        raise ValueError("Linker map missing 'Linker script and memory map'")
    lines = map_text[start:].splitlines()
    entries = []
    in_outsec = None
    i = 0
    while i < len(lines):
        ln = lines[i]
        m_top = re.match(r"^(\.(?:header|main))\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)", ln)
        if include_runtime:
            runtime = re.match(r"^(\.runtime\.\w+)(?:\s|$)", ln)
            if runtime:
                in_outsec = runtime.group(1)
                i += 1
                continue
        if m_top:
            in_outsec = m_top.group(1)
            i += 1
            continue
        if re.match(r"^\.\S+", ln) and not ln.startswith(" "):
            in_outsec = None
            i += 1
            continue
        if in_outsec:
            mf = re.match(r"^ +\*fill\*\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)", ln)
            if mf:
                entries.append((in_outsec, "*fill*", int(mf.group(1), 16), int(mf.group(2), 16), "*fill*"))
                i += 1
                continue
            ms1 = re.match(r"^ +(\.\S+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$", ln)
            if ms1:
                sec, addr, sz, obj = ms1.group(1), int(ms1.group(2), 16), int(ms1.group(3), 16), ms1.group(4)
                if sz > 0:
                    entries.append((in_outsec, sec, addr, sz, obj))
                i += 1
                continue
            ms2a = re.match(r"^ +(\.\S+)$", ln)
            if ms2a and i + 1 < len(lines):
                ms2b = re.match(r"^ +0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$", lines[i + 1])
                if ms2b:
                    sec = ms2a.group(1)
                    addr, sz, obj = int(ms2b.group(1), 16), int(ms2b.group(2), 16), ms2b.group(3)
                    if sz > 0:
                        entries.append((in_outsec, sec, addr, sz, obj))
                    i += 2
                    continue
        i += 1
    return entries


def split_entry_at_boundaries(rom_start, rom_end, boundaries):
    pts = [rom_start] + [b for b in boundaries if rom_start < b < rom_end] + [rom_end]
    return [(pts[k], pts[k + 1]) for k in range(len(pts) - 1)]


def retail_region_for_rom(rom_start, rom_end):
    if rom_end <= HEADER_SIZE:
        return "header"
    v_start = rom_to_vram(rom_start)
    v_end = rom_to_vram(rom_end)
    if v_end <= RETAIL_DATA_VRAM:
        return ".text"
    if v_start >= RETAIL_DATA_VRAM and v_end <= RETAIL_RDATA_VRAM:
        return ".data"
    if v_start >= RETAIL_RDATA_VRAM and v_end <= RETAIL_SDATA_VRAM:
        return ".rdata"
    if v_start >= RETAIL_SDATA_VRAM and v_end <= RETAIL_SBSS_VRAM:
        return ".sdata"
    if v_start >= RETAIL_SBSS_VRAM and v_end <= RETAIL_BSS_VRAM:
        return ".sbss_file_zeros"
    if v_start >= RETAIL_BSS_VRAM and v_end <= RETAIL_TSIZE_END_VRAM:
        return "loaded_zero_pad"
    if v_start >= RETAIL_TSIZE_END_VRAM:
        return "post_tsize_zero_pad"
    raise ValueError(f"Unclassified range {rom_start:#x}..{rom_end:#x} (vram {v_start:#x}..{v_end:#x})")


def build_source_for_obj(obj, root=ROOT):
    if obj == "*fill*":
        return ("linker_fill", "maintained_linker", "linker alignment fill")
    if obj == "build/asm/header.o":
        return ("asm/header.s", "retail_derived_split", "PS-X EXE header from splat")
    if obj == "build/src/save_card_icon.o":
        return ("build/save_card_pixels.inc", "retail_derived_split", "palette and frames from Rev 1")
    if obj.startswith("build/src/"):
        stem = Path(obj).stem
        return (f"src/{stem}.c", "maintained_c", f"compiled from src/{stem}.c")
    if obj.startswith("build/asm/game/"):
        stem = Path(obj).stem
        return (f"asm/game/{stem}.s", "maintained_game_asm", "project-authored game_asm")
    if obj.startswith("build/asm/sdk/"):
        stem = Path(obj).stem
        return (f"asm/sdk/{stem}.s", "maintained_sdk_hasm", "source-backed SDK hasm")
    if obj.startswith("build/sdkobj/"):
        stem = Path(obj).stem
        return (f"tools/psyq_lib/ -> {obj}", "maintained_sdkobj", "verified Sony SDK archive object")
    if obj.startswith("build/sdkfunc/"):
        stem = Path(obj).stem
        return (f"tools/psyq_lib/ -> {obj}", "maintained_sdkfunc", "verified Sony SDK function slice")
    if obj.startswith("build/asm/data/"):
        rel = obj[len("build/"): -2] + ".s"
        return (rel, "retail_derived_split", "retail-derived splat data listing")
    if obj.startswith("build/asm/"):
        rel = obj[len("build/"): -2] + ".s"
        src = root / rel
        if src.is_file():
            txt = src.read_text()
            if "invalid instruction" in txt:
                return (rel, "retail_derived_split", "Sony library 8-byte marker pad")
        return (rel, "retail_derived_split", "inter-object zero-word nop alignment pad")
    return (obj, "unresolved", "UNRESOLVED")


def reconcile(root=ROOT):
    retail_bytes = (root / "SCUS_942.49").read_bytes()
    built_bytes = (root / "build" / "scus_942.49").read_bytes()
    if built_bytes != retail_bytes:
        raise ValueError("build/scus_942.49 does not match retail SCUS_942.49")

    meta = read_retail_metadata(retail_bytes)
    verify_elf_sections(root / "build" / "scus_942.49.elf")
    raw_entries = parse_map_entries((root / "build" / "scus_942.49.map").read_text())

    # Verify strict contiguity across .header (0x0..0x800) and .main (0x80010000..0x800AF800)
    for osec, base, expected_len in [(".header", 0x0, HEADER_SIZE), (".main", LOAD_VRAM, EXPECTED_FILE_SIZE - HEADER_SIZE)]:
        sub = [e for e in raw_entries if e[0] == osec]
        cur = base
        for _, sec, addr, sz, obj in sub:
            if addr != cur:
                raise ValueError(f"Gap/overlap in {osec} at {cur:#x} (next {addr:#x}, {sec} {obj})")
            cur = addr + sz
        if cur != base + expected_len:
            raise ValueError(f"{osec} ended at {cur:#x}, expected {base + expected_len:#x}")

    # Load exact 1,231 function byte total from reference_audit.csv + open_function_inventory.csv
    with open(root / "docs" / "reference_audit.csv", newline="") as fh:
        ref_fn_bytes = sum(int(r["bytes"]) for r in csv.DictReader(fh))
    with open(root / "docs" / "open_function_inventory.csv", newline="") as fh:
        inv_rows = list(csv.DictReader(fh))
        inv_fn_bytes = sum(int(r["bytes"]) for r in inv_rows)
    total_fn_bytes = ref_fn_bytes + inv_fn_bytes
    if total_fn_bytes != 356804:
        raise ValueError(f"Unexpected 1,231-function byte total: {total_fn_bytes}")

    # Split map entries at retail region boundaries so every slice belongs to exactly one retail region.
    rom_boundaries = [
        HEADER_SIZE,
        vram_to_rom(RETAIL_DATA_VRAM),
        vram_to_rom(RETAIL_RDATA_VRAM),
        vram_to_rom(RETAIL_SDATA_VRAM),
        vram_to_rom(RETAIL_SBSS_VRAM),
        vram_to_rom(RETAIL_BSS_VRAM),
        vram_to_rom(RETAIL_TSIZE_END_VRAM),
        EXPECTED_FILE_SIZE,
    ]

    slices = []
    unresolved = []
    for osec, sec, addr, sz, obj in raw_entries:
        rom_start = addr if osec == ".header" else vram_to_rom(addr)
        rom_end = rom_start + sz
        for s_rom, e_rom in split_entry_at_boundaries(rom_start, rom_end, rom_boundaries):
            region = retail_region_for_rom(s_rom, e_rom)
            src_desc, origin_class, note = build_source_for_obj(obj, root=root)
            if region in (".sbss_file_zeros", "loaded_zero_pad", "post_tsize_zero_pad"):
                if any(b != 0 for b in retail_bytes[s_rom:e_rom]):
                    raise ValueError(f"Non-zero byte in zero region {region} {s_rom:#x}..{e_rom:#x}")
            rec = {
                "rom_start": s_rom,
                "rom_end": e_rom,
                "vram_start": 0 if region == "header" else rom_to_vram(s_rom),
                "vram_end": 0 if region == "header" else rom_to_vram(e_rom),
                "bytes": e_rom - s_rom,
                "retail_region": region,
                "map_section": sec,
                "origin_class": origin_class,
                "build_source": src_desc,
                "object": obj,
                "notes": note,
            }
            slices.append(rec)
            if origin_class == "unresolved":
                unresolved.append(rec)

    if sum(s["bytes"] for s in slices) != EXPECTED_FILE_SIZE:
        raise ValueError("Reconciled slice sum != 655,360")

    by_region_origin = Counter()
    for s in slices:
        by_region_origin[(s["retail_region"], s["origin_class"])] += s["bytes"]

    # Summarize initialized data (.data + .rdata + .sdata = 140,708 B)
    init_regions = (".data", ".rdata", ".sdata")
    init_total = sum(s["bytes"] for s in slices if s["retail_region"] in init_regions)
    init_maintained_c = sum(
        s["bytes"] for s in slices
        if s["retail_region"] in init_regions and s["origin_class"] == "maintained_c"
    )
    init_maintained_sdk = sum(
        s["bytes"] for s in slices
        if s["retail_region"] in init_regions and s["origin_class"] == "maintained_sdkobj"
    )
    init_linker_fill = sum(
        s["bytes"] for s in slices
        if s["retail_region"] in init_regions and s["origin_class"] == "maintained_linker"
    )
    init_retail_split = sum(
        s["bytes"] for s in slices
        if s["retail_region"] in init_regions and s["origin_class"] == "retail_derived_split"
    )
    if init_maintained_c + init_maintained_sdk + init_linker_fill + init_retail_split != init_total:
        raise ValueError("Initialized data accounting mismatch")

    # Non-function slices for CSV export (everything outside .text, plus .text retail pads)
    non_fn_slices = [
        s for s in slices
        if s["retail_region"] != ".text" or s["origin_class"] == "retail_derived_split"
    ]

    return {
        "meta": meta,
        "slices": slices,
        "non_fn_slices": non_fn_slices,
        "unresolved": unresolved,
        "by_region_origin": by_region_origin,
        "total_fn_bytes": total_fn_bytes,
        "text_pad_bytes": meta["text_len"] - total_fn_bytes,
        "init_data": {
            "total": init_total,
            "maintained_c": init_maintained_c,
            "maintained_sdkobj": init_maintained_sdk,
            "linker_fill": init_linker_fill,
            "retail_derived_split": init_retail_split,
        },
    }


def write_baseline_csv(result, out_path):
    fieldnames = [
        "rom_start",
        "rom_end",
        "vram_start",
        "vram_end",
        "bytes",
        "retail_region",
        "map_section",
        "origin_class",
        "build_source",
        "object",
        "notes",
    ]
    with open(out_path, "w", newline="") as fh:
        w = csv.DictWriter(fh, fieldnames=fieldnames)
        w.writeheader()
        for s in result["non_fn_slices"]:
            w.writerow({
                "rom_start": f"0x{s['rom_start']:05X}",
                "rom_end": f"0x{s['rom_end']:05X}",
                "vram_start": f"0x{s['vram_start']:08X}" if s["vram_start"] else "",
                "vram_end": f"0x{s['vram_end']:08X}" if s["vram_end"] else "",
                "bytes": s["bytes"],
                "retail_region": s["retail_region"],
                "map_section": s["map_section"],
                "origin_class": s["origin_class"],
                "build_source": s["build_source"],
                "object": s["object"],
                "notes": s["notes"],
            })


def print_report(result):
    m = result["meta"]
    bro = result["by_region_origin"]
    id_ = result["init_data"]
    print("SCUS_942.49 On-Disk Byte Reconciliation (655,360 B = 0xA0000)")
    print("=" * 72)
    print(f"  1. PS-X EXE Header (0x00000..0x00800)         : {HEADER_SIZE:9,d} B  [asm/header.s, retail-derived split]")
    print(f"  2. .text (0x80010000..0x80067514)             : {m['text_len']:9,d} B  [1,231 fns = {result['total_fn_bytes']:,} B + {result['text_pad_bytes']:,} B pad/markers]")
    print(f"       - src/*.c .text                          : {bro[('.text', 'maintained_c')]:9,d} B")
    print(f"       - asm/game/*.s .text (game_asm)          : {bro[('.text', 'maintained_game_asm')]:9,d} B")
    print(f"       - asm/sdk/*.s .text (hasm + 16 B pad)    : {bro[('.text', 'maintained_sdk_hasm')]:9,d} B")
    print(f"       - sdkobj .text (fns + 192 B obj pad)     : {bro[('.text', 'maintained_sdkobj')]:9,d} B")
    print(f"       - sdkfunc .text                          : {bro[('.text', 'maintained_sdkfunc')]:9,d} B")
    print(f"       - asm/*.s pads & Sony markers (0 fns)    : {bro[('.text', 'retail_derived_split')]:9,d} B")
    print(f"  3. Initialized Data (.data + .rdata + .sdata) : {id_['total']:9,d} B")
    print(f"       .data  (0x80067514..0x80087C7C)          : {m['data_len']:9,d} B  (C={bro[('.data','maintained_c')]:,}, sdkobj={bro[('.data','maintained_sdkobj')]:,}, fill={bro[('.data','maintained_linker')]:,}, split={bro[('.data','retail_derived_split')]:,})")
    print(f"       .rdata (0x80087C7C..0x800894C0)          : {m['rdata_len']:9,d} B  (C={bro[('.rdata','maintained_c')]:,}, sdkobj={bro[('.rdata','maintained_sdkobj')]:,}, fill={bro[('.rdata','maintained_linker')]:,}, split={bro[('.rdata','retail_derived_split')]:,})")
    print(f"       .sdata (0x800894C0..0x80089AB8)          : {m['sdata_len']:9,d} B  (C={bro[('.sdata','maintained_c')]:,}, fill={bro[('.sdata','maintained_linker')]:,}, split={bro[('.sdata','retail_derived_split')]:,})")
    print(f"       -> Maintained C init data                : {id_['maintained_c']:9,d} B")
    print(f"       -> Maintained SDK archive init data      : {id_['maintained_sdkobj']:9,d} B")
    print(f"       -> Linker alignment fill                 : {id_['linker_fill']:9,d} B")
    print(f"       -> Retail-derived split init data        : {id_['retail_derived_split']:9,d} B")
    print(f"  4. Zero-Filled On-Disk Tail (0x7A2B8..0xA0000): {m['sbss_len'] + m['loaded_zero_pad_len'] + m['post_tsize_pad_len']:9,d} B  (100% zero bytes)")
    print(f"       .sbss file zeros (0x80089AB8..0x80089D08): {m['sbss_len']:9,d} B  (C zero-init={bro[('.sbss_file_zeros','maintained_c')]:,}, sdkobj={bro[('.sbss_file_zeros','maintained_sdkobj')]:,}, split={bro[('.sbss_file_zeros','retail_derived_split')]:,})")
    print(f"       loaded pad to t_size (0x80089D08..0x8008A000): {m['loaded_zero_pad_len']:5,d} B  (C zero-init={bro[('loaded_zero_pad','maintained_c')]:,}, split={bro[('loaded_zero_pad','retail_derived_split')]:,})")
    print(f"       post-t_size file pad (0x7A800..0xA0000)  : {m['post_tsize_pad_len']:9,d} B  (C zero-init={bro[('post_tsize_zero_pad','maintained_c')]:,}, split={bro[('post_tsize_zero_pad','retail_derived_split')]:,}; not BIOS-loaded)")
    print("-" * 72)
    print(f"  TOTAL ON-DISK RECONCILED                      : {sum(s['bytes'] for s in result['slices']):9,d} B  (unresolved: {len(result['unresolved'])})")
    print()
    print("Runtime-Only BSS / SBSS Memory (tracked separately; 0 additional file bytes)")
    print(f"  .sbss (0x80089AB8..0x80089D08)                : {m['sbss_len']:9,d} B")
    print(f"  .bss  (0x80089D08..0x800D8CC8)                : {m['bss_len']:9,d} B")
    print(f"  Total zeroed by __SN_ENTRY_POINT              : {m['total_runtime_bss']:9,d} B  (1,352 B overlaps loaded zero tail; 322,760 B pure RAM)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write-csv", type=Path, help="Write non-function on-disk range CSV")
    args = ap.parse_args()
    result = reconcile(ROOT)
    print_report(result)
    if args.write_csv:
        write_baseline_csv(result, args.write_csv)
        print(f"\nWrote {args.write_csv} ({len(result['non_fn_slices'])} non-function ranges)")
    if result["unresolved"]:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
