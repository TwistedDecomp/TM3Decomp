#!/usr/bin/env python3
"""Compare the declarations of external functions called from linked game C.

Run with Python's clang.cindex bindings and a compatible libclang installed.
The reference ledger selects the game and SDK translation units. The checker
compares canonical C function types, including the type visible at each call.
"""

import argparse
import csv
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from clang import cindex

from inventory_field_accesses import GAME_END, ROOT


# The project uses the PsyQ stack argument convention. Clang needs only an
# expression with the right type to parse uses of the spawn argument macro.
CLANG_ARGS = (
    "-target", "mipsel-none-elf", "-std=gnu89", "-w",
    "-Wno-error=incompatible-pointer-types", "-Wno-error=int-conversion",
    "-Wno-error=return-type", "-DTM3_ENTITY_SPAWN_ARGS_H",
    "-DNEXT_SPAWN_ARG(cursor,type)=(*(type *)(cursor))", "-I" + str(ROOT / "include"),
)


def location(cursor):
    path = Path(cursor.location.file.name).resolve().relative_to(ROOT)
    return f"{path}:{cursor.location.line}"


def inspect_unit(unit):
    name, game = unit
    path = ROOT / "src" / (name + ".c")
    index = cindex.Index.create()
    translation = index.parse(str(path), args=CLANG_ARGS)
    checked = translation
    if not game and any(d.severity >= cindex.Diagnostic.Error for d in translation.diagnostics):
        # Only the external definitions are used from library units. Some SDK
        # bodies use lvalue casts accepted by PsyQ. Check their declarations
        # independently while keeping the definition cursors from the full AST.
        checked = index.parse(str(path), args=CLANG_ARGS,
                              options=cindex.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES)
    errors = [str(d) for d in checked.diagnostics if d.severity >= cindex.Diagnostic.Error]
    if errors:
        raise ValueError("\n".join(errors))
    signatures = set()
    calls = set()
    for function in translation.cursor.get_children():
        if function.kind != cindex.CursorKind.FUNCTION_DECL or not function.location.file:
            continue
        defined = function.is_definition()
        if function.linkage != cindex.LinkageKind.INTERNAL and (game or defined):
            signatures.add((function.spelling, function.type.get_canonical().spelling,
                            location(function)))
        if game and defined:
            for node in function.walk_preorder():
                if node.kind != cindex.CursorKind.CALL_EXPR:
                    continue
                target = node.referenced
                if (target and target.kind == cindex.CursorKind.FUNCTION_DECL
                        and target.linkage != cindex.LinkageKind.INTERNAL):
                    calls.add(target.spelling)
                    signatures.add((target.spelling, target.type.get_canonical().spelling,
                                    location(node)))
    return signatures, calls


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-j", type=int, default=4, help="parallel translation units")
    args = parser.parse_args()
    with (ROOT / "docs/reference_audit.csv").open() as ledger:
        units = {(row["object"], int(row["address"], 16) < GAME_END)
                 for row in csv.DictReader(ledger)}
    signatures = defaultdict(lambda: defaultdict(set))
    targets = set()
    with ProcessPoolExecutor(args.j) as executor:
        for entries, calls in executor.map(inspect_unit, sorted(units), chunksize=4):
            targets.update(calls)
            for name, signature, site in entries:
                signatures[name][signature].add(site)
    targets.difference_update({"__builtin_alloca", "__builtin_memcpy"})
    conflicts = sorted(name for name in targets if len(signatures[name]) > 1)
    for name in conflicts:
        print(name)
        for signature, sites in sorted(signatures[name].items()):
            print(f"  {signature}  ({', '.join(sorted(sites))})")
    game_count = sum(game for _, game in units)
    print(f"{game_count} game units, {len(units) - game_count} library units, "
          f"{len(targets)} direct external callees, {len(conflicts)} conflicting names")
    return int(bool(conflicts))


if __name__ == "__main__":
    raise SystemExit(main())
