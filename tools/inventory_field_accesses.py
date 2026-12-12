#!/usr/bin/env python3
"""List literal displacements on raw pointers in linked game C and its inline headers."""
import argparse
import bisect
import csv
import json
from concurrent.futures import ThreadPoolExecutor
from functools import lru_cache
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
GAME_END = 0x8005650C
WRAPPERS = {"ParenExpr", "ImplicitCastExpr", "ConstantExpr"}


def unwrap(expr):
    while expr["kind"] in WRAPPERS and expr.get("inner"):
        expr = expr["inner"][0]
    return expr


@lru_cache(None)
def source(path):
    data = (ROOT / path).read_bytes()
    return data, [i for i, value in enumerate(data) if value == 10]


@lru_cache(None)
def macro_definition_lines(path):
    definition = False
    lines = set()
    for number, line in enumerate(source(path)[0].splitlines(), 1):
        if definition or re.match(rb"\s*#\s*define\b", line):
            lines.add(number)
            definition = line.endswith(b"\\")
    return lines


def raw_access(node):
    kind = node.get("kind")
    integer_address = kind == "CStyleCastExpr" and node.get("castKind") == "IntegralToPointer"
    if integer_address:
        node = unwrap(node["inner"][0])
        kind = node["kind"]
    if kind == "BinaryOperator" and node.get("opcode") in {"+", "-"}:
        base, index = node["inner"]
        form = ("address " if integer_address else "pointer ") + node["opcode"]
    elif kind == "ArraySubscriptExpr" and not integer_address:
        base, index = node["inner"]
        form = "index"
    else:
        return
    index = unwrap(index)
    if index["kind"] == "UnaryOperator" and index.get("opcode") == "-":
        index = unwrap(index["inner"][0])
    if index["kind"] != "IntegerLiteral":
        return
    pointer = base.get("type", {}).get("qualType", "")
    base = unwrap(base)
    if not integer_address and not pointer.endswith("*"):
        return
    if form == "index":
        # Named arrays (matrix columns, vector components, etc.) already have a layout.
        if base["kind"] != "CStyleCastExpr" and not re.fullmatch(
                r"(?:const )?(?:[us](?:8|16|32|64)|f32|(?:unsigned |signed )?(?:char|short|int|long)) \*", pointer):
            return
        if "[" in base.get("type", {}).get("qualType", ""):
            return
    return form, pointer


def family(path, function, expr, pointer):
    """Group syntactic hits by the record or stream used in these game sources."""
    unit = Path(path).stem
    if "EntityHeader" in expr or pointer == "EntityHeader *":
        return "entity header and payload"
    if "HeapBlock" in expr:
        return "heap block"
    if "0x1F800" in expr or expr == "screen - 3":
        return "GTE scratchpad"
    if ("arguments" in expr or re.search(r"\bargs\b", expr) or expr == "&format + 1"
            or unit == "initialize_delayed_callback"):
        return "call arguments"
    if unit in {"controller_packet_decode", "cd_audio"}:
        return "device response bytes"
    if (unit in {"upload_masked_vram_image", "upload_tim_image", "upload_vram_image", "asset_section"}
            or "terrainTexturePlacements" in expr or unit in {"level_preview_asset", "terrain_loader",
                                                             "terrain_background", "vab_sample_upload"}):
        return "asset records and texture placements"
    if ("packet" in expr.lower() or "polygon +" in expr or "cursor" in expr or "orderingTable" in expr
            or unit == "view_list_draw" or expr.startswith("out -")):
        return "render packets and ordering tables"
    if unit in {"card_menu", "card_status_text", "player_menu", "text_lines", "menu_options",
                "battle_messages", "draw_centered_text_block", "level_preview_lighting", "draw_level_preview",
                "card_timeout", "update_sound_volume_choice"}:
        return "menu, font and frame state"
    if (unit in {"owner_effect_transform", "jittered_effect_transform", "compute_vehicle_forward_effect_step",
                 "vehicle_spawn_callbacks", "spawn_ground_vortex_special", "fire_sweet_tooth_special",
                 "fire_ghost_missile_special", "apply_missile_vehicle_impact", "contact_impulse", "vehicle_contact_acceleration",
                 "vehicle_effect", "ribbon_path", "tracked_sound", "tracked_effect_position",
                 "entity_forward_test", "entity_render", "draw_animated_effect"}
            or "0xFC8" in expr or function in {"applyNapalmVehicleContact", "spawnFreezeSurfaceBurst"}):
        if "0x" in expr or " + 8" in expr or expr in {"other[8]", "other[9]"}:
            return "vehicle, projectile and effect payloads"
    if unit in {"encode_card_title_string", "decode_card_title_string", "get_card_title_glyph_bitmap", "align_address_to_word"}:
        return "byte streams and alignment"
    return "array elements and traversal"


def scan_unit(path):
    # The retail va_arg advances a cast lvalue, a GNU 2.x extension. For type
    # discovery only, expose the same result type at these macro call sites.
    args = ["clang", "-target", "mipsel-none-elf", "-std=gnu89", "-w",
            "-Wno-error=incompatible-pointer-types", "-Wno-error=int-conversion",
            "-Wno-error=return-type", "-DTM3_ENTITY_SPAWN_ARGS_H",
            "-DNEXT_SPAWN_ARG(cursor,type)=(*(type *)(cursor))",
            "-Iinclude", "-fsyntax-only", "-Xclang", "-ast-dump=json", str(path)]
    result = subprocess.run(args, cwd=ROOT, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stderr.decode())
    rows = set()
    current_file = str(path)
    for decl in json.loads(result.stdout)["inner"]:
        loc = decl.get("loc", {})
        loc = loc.get("expansionLoc", loc)
        current_file = loc.get("file", current_file)
        if decl["kind"] != "FunctionDecl" or not current_file.startswith(("src/", "include/")):
            continue
        stack = [n for n in decl.get("inner", []) if n["kind"] == "CompoundStmt"]
        while stack:
            node = stack.pop()
            stack.extend(node.get("inner", []))
            access = raw_access(node)
            if not access:
                continue
            start, end = (node["range"][k] for k in ("begin", "end"))
            if all(loc.get("expansionLoc", {}).get("isMacroArgExpansion") for loc in (start, end)):
                start, end = start["spellingLoc"], end["spellingLoc"]
            if "offset" not in start or "offset" not in end:
                continue  # Mixed macro-body/argument ranges have no contiguous spelling.
            filename = start.get("file", current_file)
            if filename != end.get("file", filename) or not filename.startswith(("src/", "include/")):
                continue
            data, newlines = source(filename)
            pos = start["offset"]
            finish = end["offset"] + end["tokLen"]
            if not 0 <= pos < finish <= len(data):
                continue
            expr = data[pos:finish].decode()
            line = bisect.bisect_left(newlines, pos)
            if line + 1 in macro_definition_lines(filename):
                continue  # Nested expansion can put the spelling location inside another macro.
            column = pos - (newlines[line - 1] if line else -1)
            expr = " ".join(expr.split())
            form, pointer = access
            rows.add((family(filename, decl["name"], expr, pointer), filename,
                      line + 1, column, decl["name"], form, pointer, expr))
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-j", type=int, default=4, help="parallel Clang processes")
    args = parser.parse_args()
    with (ROOT / "docs/reference_audit.csv").open() as ledger:
        paths = {Path("src", row["object"] + ".c") for row in csv.DictReader(ledger)
                 if int(row["address"], 16) < GAME_END}
    with ThreadPoolExecutor(args.j) as pool:
        rows = set().union(*pool.map(scan_unit, sorted(paths)))
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("family", "file", "line", "column", "function", "form", "base_type", "expression"))
    writer.writerows(sorted(rows))


if __name__ == "__main__":
    main()
