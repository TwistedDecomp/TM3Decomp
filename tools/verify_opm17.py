"""Cross-check the three resident function inventories against linked contributions."""
import argparse
import csv
import io
import struct
from collections import Counter
from pathlib import Path
import tempfile

import build_opm17 as demo
from opm17_objects import inputs
from verify_us10 import check_startup, read_image


def shared_functions(retail):
    # The checked-division objects are assembled from the same compiler listing.
    placed = {(r["object"].replace("build/opm17/checked/", "build/src/"), r["section"]): r
              for r in demo.rows("shared_sections.csv")}
    contributions = [(key, start, size, placed[key]) for path, section, start, size in inputs()
                     if (key := (path, section)) in placed]
    result = {}
    for row in retail:
        address, size = int(row["us10_address"], 16), int(row["us10_bytes"])
        for key, start, length, dest in contributions:
            if not start <= address or address + size > start + length:
                continue
            base, extent = int(dest["address"], 16), int(dest["bytes"])
            if length == extent:
                result[row["us10_symbol"]] = (base + address - start, size, "shared input section")
            elif start == address and size == length and dest["object"].startswith("build/opm17/checked/"):
                result[row["us10_symbol"]] = (base, extent, "shared C with checked division")
            break
    return result


def counterparts(sdk, ranges, retail):
    result = shared_functions(retail)
    game_names = {"main": "main", "battle_settings": "initializeBattleSettings",
                  "campaign_round": "updateCampaignRound"}
    for row in demo.rows("game_sections.csv"):
        unit, section = row["unit"], row["section"]
        if unit in game_names or (unit in ("cd_audio", "player_menu") and section != ".sdata"):
            name = game_names.get(unit, section[1:])
            address = int(row["address"], 16)
            length, owner = ranges[address]
            if owner != unit:
                raise ValueError(f"{name}: expected linked owner {unit}")
            result[name] = address, length, "version-conditional C"
    result.update({
        "loadAndPlayMovieOverlay": (0x80060ba0, 76, "resident C wrapper"),
        "InitGeom": (0x80066378, 128, "LIBGTE MSC00 export"),
        "_96_remove": (0x8006c5e8, 12, "LIBAPI C114 export"),
        "__SN_ENTRY_POINT": (demo.ORIGIN, 124, "launcher assembly entry"),
        "__main": (0x8001847c, 8, "launcher compiler init stub"),
    })
    with tempfile.TemporaryDirectory() as work:
        units = demo.pad_units(sdk, Path(work))
    procedures = {(r["member"], int(r["offset"], 16)): (r["sdk_name"], int(r["bytes"]))
                  for r in demo.rows("pad_procedures.csv")}
    private = demo.rows("pad_internal.csv")
    for row, unit in zip(demo.rows("pad_sections.csv"), units, strict=True):
        base = int(row[".text"], 16)
        length, owner = ranges[base]
        if owner != unit.name:
            raise ValueError(f"{unit.name}: unexpected linked owner")
        entries = [(offset, name, True) for section, offset, name in unit.exports
                   if unit.bases.get(section) == base]
        entries.extend((int(r["offset"], 16), r["us10_symbol"], False)
                       for r in private if r["member"] == unit.name)
        end = length
        for offset, name, exported in sorted(entries, reverse=True):
            if not 0 <= offset < end or offset % 4:
                raise ValueError(f"{unit.name}: invalid procedure offset {offset:#x}")
            size = ""
            evidence = f"{unit.name} SDK export" if exported else f"{unit.name} internal, inferred name"
            record = procedures.pop((unit.name, offset), None)
            if record:
                sdk_name, size = record
                if not 0 < size <= end - offset or size % 4 or (exported and name != sdk_name):
                    raise ValueError(f"{unit.name}::{sdk_name}: invalid procedure receipt")
                evidence = f"{unit.name}::{sdk_name}, DTL-S2340 procedure match"
            result["CheckPadVSync" if name == "PadChkVsync" else name] = base + offset, size, evidence
            end = offset
    if procedures:
        raise ValueError(f"unmapped DTL-S2340 procedures: {sorted(procedures)}")
    for name in ("setIntroTrackMixVolume", "restoreMusicMixVolume", "__do_global_dtors"):
        result[name] = None, "", "no linked counterpart"
    return result


def check_controller_calls(image, result):
    # These three private entries changed enough to lose their retail signatures.
    # Their calls distinguish them from the nearby serial and multitap routines.
    calls = (
        ("stepPadSerialTransfer", 0x54, "setRC2wait"),
        ("stepPadSerialTransfer", 0x5c, "_padClrIntSio0"),
        ("resetPadPortState", 0x44, "resetPadPortState"),
        ("advancePadSerialPort", 0x80, "_mtapFailAuto"),
        ("advancePadSerialPort", 0x88, "shiftPadCommandHistory"),
    )
    for caller, offset, callee in calls:
        pos = demo.file_offset(result[caller][0] + offset)
        word, = struct.unpack_from("<I", image, pos)
        if word != (0x0c000000 | ((result[callee][0] >> 2) & 0x03ffffff)):
            raise ValueError(f"{caller}+{offset:#x}: expected call to {callee}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk-dir", type=Path, default=Path("build/tmp/rtl42src/LIB"))
    parser.add_argument("--write-map", action="store_true")
    args = parser.parse_args()
    with Path("docs/us10_functions.csv").open() as f:
        retail = list(csv.DictReader(f))
    with Path("build/opm17/ranges.csv").open() as f:
        ranges = {int(row["file_start"], 16) + demo.ORIGIN - 0x800:
                  (int(row["bytes"]), row["contribution"]) for row in csv.DictReader(f)}
    image = read_image(Path("build/opm17/SAMP.USA"), demo.DIGEST)
    result = counterparts(args.sdk_dir, ranges, retail)
    check_controller_calls(image, result)
    startup = demo.symbol_map("game_symbols.csv")
    for name in ("main", "VectorNormal"):
        startup[name] = result[name][0]
    check_startup(image, startup, 0x10c)
    stream = io.StringIO()
    out = csv.writer(stream, lineterminator="\n")
    fields = ["rev1_symbol", "rev1_address", "us10_symbol", "us10_address"]
    out.writerow(fields + ["opm_address", "opm_bytes", "evidence"])
    seen, counts = set(), Counter()
    for row in retail:
        name = row["us10_symbol"]
        address, length, evidence = result[name]
        if address is not None:
            # The retail inventory includes named subranges in the Sony normalization core.
            if address in seen or not demo.ORIGIN <= address < 0x80072b70 or address % 4:
                raise ValueError(f"{name}: invalid or duplicate text address {address:#x}")
            if not any(base <= address and address + (length or 4) <= base + size
                       and "alignment" not in owner for base, (size, owner) in ranges.items()):
                raise ValueError(f"{name}: crosses linked input boundary")
            seen.add(address)
        counts[evidence] += 1
        out.writerow([row[f] for f in fields] + [hex(address) if address is not None else "", length, evidence])
    path = demo.LAYOUT / "functions.csv"
    if args.write_map:
        path.write_text(stream.getvalue())
    elif path.read_text() != stream.getvalue():
        raise ValueError("OPM function map differs from the linked objects")
    print(f"{len(seen)} demo counterparts across {len(retail)} retail inventory rows, "
          f"{counts['no linked counterpart']} without a linked counterpart")


if __name__ == "__main__":
    main()
