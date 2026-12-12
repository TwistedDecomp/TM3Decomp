#!/usr/bin/env python3
"""Check external objects referenced by linked game functions and game data initializers."""

import argparse
import csv
import re
import subprocess
from bisect import bisect_left, bisect_right
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor
from itertools import combinations
from typing import NamedTuple

from clang import cindex

from audit_direct_call_types import CLANG_ARGS, GAME_END, ROOT, location

K = cindex.CursorKind
T = cindex.TypeKind


class Declaration(NamedTuple):
    ctype: str
    site: str
    owner: bool
    array: bool
    layout: tuple | None
    size: int


def external_object(cursor):
    # Clang reports external linkage for file-scope register bindings.
    # Their values live in CPU registers and have no ELF data symbol.
    return (cursor.kind == K.VAR_DECL and cursor.linkage == cindex.LinkageKind.EXTERNAL
            and cursor.storage_class != cindex.StorageClass.REGISTER)


def record_layout(ctype):
    # Two private typedefs can have identical canonical spellings and describe
    # different records. Follow the variable's array and pointer declarators.
    while ctype.kind in (T.POINTER, T.CONSTANTARRAY, T.INCOMPLETEARRAY):
        if ctype.kind == T.POINTER:
            ctype = ctype.get_pointee()
        else:
            ctype = ctype.element_type
        ctype = ctype.get_canonical()
    if ctype.kind == T.RECORD:
        definition = ctype.get_declaration().get_definition()
        if definition:
            fields = tuple((field.spelling, field.type.get_canonical().spelling,
                            field.get_field_offsetof(), field.get_bitfield_width())
                           for field in definition.type.get_fields())
            return ctype.get_size(), ctype.get_align(), fields
    return None


def inspect_unit(unit):
    stem, game = unit
    options = 0 if game else cindex.TranslationUnit.PARSE_SKIP_FUNCTION_BODIES
    translation = cindex.Index.create().parse(str(ROOT / 'src' / (stem + '.c')),
                                              args=CLANG_ARGS, options=options)
    errors = [str(d) for d in translation.diagnostics if d.severity >= cindex.Diagnostic.Error]
    if errors:
        raise ValueError('\n'.join(errors))
    declarations = set()
    uses = set()

    def declare(node):
        if external_object(node):
            ctype = node.type.get_canonical()
            # A file-scope tentative definition also supplies C storage.
            owner = node.is_definition() or node.storage_class != cindex.StorageClass.EXTERN
            declaration = Declaration(ctype.spelling, location(node), owner,
                                      ctype.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY),
                                      record_layout(ctype), ctype.get_size())
            declarations.add((node.spelling, declaration))

    for top in translation.cursor.get_children():
        declare(top)
        if game and top.kind in (K.VAR_DECL, K.FUNCTION_DECL):
            for node in top.walk_preorder():
                if node.kind == K.DECL_REF_EXPR and node.referenced and external_object(node.referenced):
                    uses.add(node.referenced.spelling)
                elif node.kind == K.VAR_DECL and node.semantic_parent.kind != K.TRANSLATION_UNIT:
                    declare(node)
    return declarations, uses


def compatible(a, b, arrays):
    if a == b:
        return True
    if arrays:
        left, right = (re.search(r'\[\d*\]', t) for t in (a, b))
        if left and right and '[]' in (left.group(), right.group()):
            return a[:left.start()] + a[left.end():] == b[:right.start()] + b[right.end():]
    return False


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('-j', type=int, default=4)
    parser.add_argument('--inventory', type=str, help='write addresses, C owners and declaration sites to CSV')
    args = parser.parse_args()
    build = ROOT / 'build'
    linker_map = (build / 'scus_942.49.map').read_text()
    units = set(re.findall(r'build/src/(\w+)\.o\b', linker_map))
    with (ROOT / 'docs/reference_audit.csv').open() as ledger:
        function_units = {row['object']: int(row['address'], 16) < GAME_END
                          for row in csv.DictReader(ledger)}
    if not units or function_units.keys() - units:
        raise ValueError('linked C objects disagree with the reference ledger')
    listing = subprocess.check_output(['mipsel-linux-gnu-nm', '-gn', '--defined-only',
                                       build / 'scus_942.49.elf'], text=True)
    addresses = {name: address for address, name in re.findall(r'^(\w+) \w (\S+)$', listing, re.M)}
    declarations = defaultdict(set)
    used = set()
    with ProcessPoolExecutor(args.j) as executor:
        work = sorted((stem, function_units.get(stem, True)) for stem in units)
        for entries, references in executor.map(inspect_unit, work, chunksize=4):
            for name, entry in entries:
                declarations[name].add(entry)
            used.update(references)
    names_at = defaultdict(list)
    used_addresses = set()
    for name in declarations.keys() & addresses.keys():
        address = int(addresses[name], 16)
        names_at[address].append(name)
        if name in used:
            used_addresses.add(address)
    starts = sorted(used_addresses)
    conflicts = 0
    inventory = []
    for name in sorted(used):
        rows = declarations[name]
        signatures = {(r.ctype, r.array) for r in rows}
        layouts = {r.layout for r in rows if r.layout is not None}
        sites = sorted({r.site for r in rows})
        owners = sorted({r.site for r in rows if r.owner})
        different = any(not compatible(a, b, aa and ab)
                        for (a, aa), (b, ab) in combinations(signatures, 2))
        if different or len(layouts) > 1 or not rows or name not in addresses:
            conflicts += 1
            print(name, addresses.get(name, '(missing from ELF)'))
            for row in sorted(rows, key=lambda r: (r.site, r.ctype)):
                print(f'  {row.site}  {row.ctype}')
            if len(layouts) > 1:
                print('  record definitions differ')
        types = sorted({t.replace(str(ROOT) + '/', '') for t, _ in signatures})
        if args.inventory:
            address = int(addresses.get(name, '0'), 16)
            sizes = sorted({r.size for r in rows if r.size >= 0})
            aliases = sorted(set(names_at[address]) - {name})
            # Another label inside a declared interval can be a field or a
            # channel alias. Report these without assuming allocation bounds.
            interior = starts[bisect_right(starts, address):
                              bisect_left(starts, address + max(sizes, default=0))]
            interior_names = sorted(n for a in interior for n in names_at[a] if n in used)
            inventory.append((name, addresses.get(name, ''), ' | '.join(types),
                              ' | '.join(map(str, sizes)), ' | '.join(owners), ' | '.join(sites),
                              ' | '.join(aliases), ' | '.join(interior_names)))
    if args.inventory:
        with open(args.inventory, 'w', newline='') as output:
            writer = csv.writer(output)
            writer.writerow(('symbol', 'address', 'types', 'declared_bytes', 'c_definitions',
                             'declarations', 'same_address', 'interior_references'))
            writer.writerows(inventory)
    print(f'{sum(function_units.values())} game function units, {len(units - function_units.keys())} '
          f'data units, {sum(not game for game in function_units.values())} library units, '
          f'{len(used)} referenced objects, {conflicts} conflicting or unresolved names')
    return int(bool(conflicts))


if __name__ == '__main__':
    raise SystemExit(main())
