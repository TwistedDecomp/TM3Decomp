"""Regression cases from the byte-match audit. Run from a built project root."""
import csv
from contextlib import chdir
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import extract_sdk_func
import extract_sdk_obj
import func_index
import match_integrity


class LinkedObjectScreen(unittest.TestCase):
    def test_sdk_assembly_ranges(self):
        # Zero SDK functions remain linked from generated disassembly.
        remaining_sdk_asm = [
            f for f in func_index.index().values()
            if f["status"] == "asm" and (f["psyq"] or f.get("libgcc"))
        ]
        self.assertEqual(remaining_sdk_asm, [])
        for stem, spec in extract_sdk_obj.SDK_OBJECTS.items():
            obj = f"build/sdkobj/{stem}.o"
            for fn, row in extract_sdk_obj.load_receipt_rows(spec):
                size = int(row["bytes"])
                with self.subTest(sdkobj=stem, fn=fn["symbol"]):
                    record = func_index.get(fn["alias"])
                    self.assertEqual((record["status"], record["vram"], record["size"], record["obj"]),
                                     ("sdkobj", fn["address"], size, obj))
                    self.assertFalse(record["padding"])
                    self.assertTrue(record["psyq"] or record["libgcc"])
        for stem, spec in extract_sdk_func.SDK_FUNCS.items():
            obj = f"build/sdkfunc/{stem}.o"
            row = extract_sdk_func.load_receipt_row(stem, spec)
            size = int(row["bytes"])
            with self.subTest(sdkfunc=stem, fn=spec["sdk_symbol"]):
                record = func_index.get(spec["tm3_function"])
                self.assertEqual((record["status"], record["vram"], record["size"], record["obj"]),
                                 ("sdkfunc", spec["address"], size, obj))
                self.assertFalse(record["padding"])
                self.assertTrue(record["psyq"] or record["libgcc"])
        self.assertTrue(func_index.get("func_8005B214")["padding"])

    def test_every_credited_function_is_in_the_goal_denominator(self):
        seen = set()
        with open("docs/reference_audit.csv", newline="") as ledger:
            for row in csv.DictReader(ledger):
                if row["result"] != "exact":
                    continue
                address = int(row["address"], 16)
                with self.subTest(name=row["function"], address=row["address"]):
                    record = func_index.get(row["function"])
                    self.assertIsNotNone(record)
                    self.assertFalse(record["padding"])
                    self.assertEqual((record["vram"], record["size"]),
                                     (address, int(row["bytes"])))
                    self.assertNotIn(address, seen)
                seen.add(address)

    def test_assembly_imports_aliases_and_register_constraints_are_excluded(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            source = root / "src/example.c"
            assembly = root / "build/src/example.s"
            source.parent.mkdir()
            assembly.parent.mkdir(parents=True)
            source.write_text('extern int helper(int) __asm__(".L8005B21C");')
            assembly.write_text('#APP\n.include "include/labels.inc"\n#NO_APP\n')
            with patch.object(match_integrity, "Path", side_effect=lambda path: root / path):
                self.assertEqual(match_integrity.source_tier("example"), "SYMBOL_ALIAS")
                source.write_text('int example(int x) { register int out __asm__("$2") = x; return out; }')
                self.assertEqual(match_integrity.source_tier("example"), "ASM_CONSTRAINT")
                source.write_text('INCLUDE_ASM("game", example);')
                self.assertEqual(match_integrity.source_tier("example"), "ASM_IMPORT")

    def test_known_source_forms(self):
        overrides = match_integrity.per_function_vars()
        examples = {
            "check_pad_vsync": "CANDIDATE_PSYQ43",
            "draw_otag": "CANDIDATE_PSYQ46",
            "find_entity_map_tile": "CANDIDATE_SN28",
            "auger_part_matrix": "CANDIDATE_SN28",
            "particle_update": "CANDIDATE_SN28",
            "scale_throttle_to_probe_hit": "CANDIDATE_SN28",
            "append_wheel_trail": "CANDIDATE_SN28",
            "spawn_missile_surface_burst": "CANDIDATE_SN28",
            "tile_map": "CANDIDATE_SN28",
        }
        for name, tier in examples.items():
            with self.subTest(name=name):
                self.assertEqual(match_integrity.classify(name, overrides), tier)

    def test_inline_assembly_and_whole_body_wrapper_are_excluded(self):
        with TemporaryDirectory() as directory, chdir(directory):
            Path("src").mkdir()
            Path("build/src").mkdir(parents=True)
            source = Path("src/example.c")
            source.write_text('int example(int x) { __asm__("nop"); return x; }')
            Path("build/src/example.s").write_text('#APP\nnop\n#NO_APP\n')
            self.assertEqual(match_integrity.classify("example", {}), "INLINE_ASM")
            source.write_text('void example(void) {\n__asm__(\n'
                              '"nop\\n"\n"nop\\n"\n"nop\\n");\n}')
            self.assertEqual(match_integrity.classify("example", {}), "ASM_WRAPPER")

    def test_cop2_only_gte_allowlist_and_strict_rejections(self):
        # Pure COP2/GTE blocks pass.
        self.assertTrue(match_integrity.is_cop2_only_asm_block(
            "\tlwc2 $0, 0($4)\n\tlwc2 $1, 4($4)\n\tcop2 0x180001\n\tswc2 $14, 0($5)\n"
            "\tmtc2 $6, $8\n\tmfc2 $2, $24\n\tctc2 $7, $0\n\tcfc2 $3, $31\n"
        ))
        self.assertTrue(match_integrity.is_cop2_only_asm_block("\tlwc2 $0, 16($sp)\n"))
        # Paired lw -> ctc2 GTE matrix loads pass; unpaired lw is still rejected.
        self.assertTrue(match_integrity.is_cop2_only_asm_block(
            "\tlw $2, 0($4)\n\tlw $3, 4($4)\n\tctc2 $2, $0\n\tctc2 $3, $1\n"
        ))
        self.assertFalse(match_integrity.is_cop2_only_asm_block(
            "\tlw $2, 0($4)\n\tlw $3, 4($4)\n\tctc2 $2, $0\n"
        ))
        # Empty barriers, nop, general MIPS ops, directives, and labels are rejected.
        for bad in (
            "",
            "   \n\t  ",
            "\tnop\n",
            "\tcop2 0x180001\n\tnop\n",
            "\taddu $2, $3, $4\n",
            "\tlwc2 $0, 0($4)\n\tlw $2, 0($4)\n",
            "\tli $8, 4096\n\tsw $0, 4($4)\n",
            "\tmove $2, $4\n",
            "\t.word 0x4a180001\n",
            "\tcop2 0x180001; addu $2, $2, $3\n",
            "label:\n\tcop2 0x180001\n",
        ):
            with self.subTest(bad=bad):
                self.assertFalse(match_integrity.is_cop2_only_asm_block(bad))

        with TemporaryDirectory() as directory, chdir(directory):
            Path("src").mkdir()
            Path("build/src").mkdir(parents=True)
            source = Path("src/gte_example.c")
            asm = Path("build/src/gte_example.s")
            # Clean C calling gte_macros.h (zero raw asm in src/*.c) with COP2-only #APP passes.
            source.write_text('#include "gte_macros.h"\nvoid gte_example(void *v) { gte_ldv0(v); gte_rtps(); }\n')
            asm.write_text(
                '#APP\n.include "include/labels.inc"\n#NO_APP\n'
                '#APP\n\tlwc2 $0, 0($4)\n\tlwc2 $1, 4($4)\n\tcop2 0x0180001\n#NO_APP\n'
            )
            self.assertEqual(match_integrity.classify("gte_example", {}), "CANDIDATE_DEFAULT")
            # Raw asm directly in src/*.c (even COP2!) is still rejected.
            source.write_text('void gte_example(void) { __asm__ volatile("cop2 0x0180001"); }\n')
            self.assertEqual(match_integrity.classify("gte_example", {}), "REVIEW")
            # Sneaking an integer MIPS instruction into #APP is rejected as INLINE_ASM.
            source.write_text('#include "gte_macros.h"\nvoid gte_example(void *v) { gte_ldv0(v); }\n')
            asm.write_text(
                '#APP\n.include "include/labels.inc"\n#NO_APP\n'
                '#APP\n\tlwc2 $0, 0($4)\n\taddu $2, $2, $3\n#NO_APP\n'
            )
            self.assertEqual(match_integrity.classify("gte_example", {}), "INLINE_ASM")
            # Empty #APP barrier alongside COP2 is rejected as ASM_CONSTRAINT.
            asm.write_text(
                '#APP\n.include "include/labels.inc"\n#NO_APP\n'
                '#APP\n\tcop2 0x0180001\n#NO_APP\n'
                '#APP\n#NO_APP\n'
            )
            self.assertEqual(match_integrity.classify("gte_example", {}), "ASM_CONSTRAINT")

    def test_labels_inc_with_const_pool_only_allows_pure_data(self):
        self.assertTrue(match_integrity.is_labels_inc_with_const_pool(
            '\t.include "include/labels.inc"\n\n\t.sdata\n\t.align\t2\n$LC0:\n\t.byte\t1\n\t.byte\t-1\n'
        ))
        self.assertFalse(match_integrity.is_labels_inc_with_const_pool(
            '\t.include "include/labels.inc"\n\tnop\n'
        ))
        self.assertFalse(match_integrity.is_labels_inc_with_const_pool(
            '\t.sdata\n$LC0:\n\t.byte\t1\n'
        ))

    def test_project_authored_game_asm_verified_and_zero_c_credit(self):
        verified = match_integrity.verify_game_asm_entries()
        self.assertEqual(verified, {})
        # Zero game AND zero SDK functions remain linked from generated disassembly!
        remaining_asm = [
            f for f in func_index.index().values()
            if f["status"] == "asm" and not f["padding"]
        ]
        self.assertEqual(remaining_asm, [])
        # Confirm zero overlap with C credit ledger (docs/reference_audit.csv)
        with open("docs/reference_audit.csv", newline="") as ledger:
            credited_addrs = {int(r["address"], 16) for r in csv.DictReader(ledger)}
        self.assertFalse(set(verified) & credited_addrs)
        # Confirm func_index distinguishes game_asm, hasm, sdkobj, and sdkfunc
        self.assertEqual(func_index.get("func_8001E430")["status"], "carved")
        self.assertEqual(func_index.get("func_8001477C")["status"], "carved")
        self.assertEqual(func_index.get("func_80013D64")["status"], "carved")
        self.assertEqual(func_index.get("func_800138A0")["status"], "carved")
        self.assertEqual(func_index.get("func_80014128")["status"], "carved")
        self.assertEqual(func_index.get("func_80015684")["status"], "carved")
        self.assertEqual(func_index.get("func_80010000")["status"], "carved")
        self.assertEqual(func_index.get("func_800103A4")["status"], "carved")
        self.assertEqual(func_index.get("func_80010764")["status"], "carved")
        self.assertEqual(func_index.get("func_80010B1C")["status"], "carved")
        self.assertEqual(func_index.get("func_800156B8")["status"], "carved")
        self.assertEqual(func_index.get("func_8005CD2C")["status"], "hasm")
        self.assertEqual(func_index.get("func_8004A82C")["status"], "carved")

    def test_game_asm_screening_rejects_copied_disasm_and_embedded_bytes(self):
        valid = (
            "/* Project-authored game assembly for helper (original authorship unknown). */\n"
            ".include \"macro.inc\"\n"
            ".section .text, \"ax\"\n"
            "glabel sampleFn\n"
            "    addu $v0, $a0, $a1\n"
            "    jr $ra\n"
            "     nop\n"
            "endlabel sampleFn\n"
        )
        self.assertEqual(match_integrity.screen_game_asm_source(valid), [])

        bad_cases = {
            "spimdisasm_banner": "/* Generated by spimdisasm 1.40.3 */\n" + valid,
            "splat_dump_comment": valid.replace("addu $v0", "/* 4F7C 8001477C 00851021 */ addu $v0"),
            "nonmatching_marker": "nonmatching sampleFn, 0x10\n" + valid,
            "splat_addr_label": valid.replace("jr $ra", ".L80014780:\n    jr $ra"),
            "raw_word_blob": valid.replace("addu $v0, $a0, $a1", ".word 0x00851021"),
            "raw_byte_blob": valid.replace("addu $v0, $a0, $a1", ".byte 0x21, 0x10, 0x85, 0x00"),
            "raw_half_blob": valid.replace("addu $v0, $a0, $a1", ".half 0x1021"),
            "raw_short_blob": valid.replace("addu $v0, $a0, $a1", ".short 0x1021"),
            "incbin_blob": valid.replace("addu $v0, $a0, $a1", '.incbin "SCUS_942.49", 0x800, 12'),
            "no_doc_comment": "\n".join(valid.splitlines()[1:]) + "\n",
        }
        for label, text in bad_cases.items():
            with self.subTest(case=label):
                self.assertTrue(match_integrity.screen_game_asm_source(text))

    def test_verify_game_asm_entries_rejects_rename_byte_diff_and_unpreserved_split(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "docs").mkdir()
            (root / "config").mkdir()
            (root / "asm/game").mkdir(parents=True)
            (root / "build/asm/game").mkdir(parents=True)

            valid_src = (
                "/* Project-authored game assembly stub for integrity unit test. */\n"
                ".section .text, \"ax\"\n"
                "glabel sampleFn\n"
                "    jr $ra\n"
                "     nop\n"
                "endlabel sampleFn\n"
            )
            (root / "asm/game/sample.s").write_text(valid_src)
            (root / "build/asm/game/sample.o").write_bytes(b"")
            (root / "docs/open_function_inventory.csv").write_text(
                "address,function,bytes,region,library,draft,draft_differing_words,linked_as,classification,secondary_differing_words,prior_revision_best\n"
                "0x80010000,func_80010000,8,game,,,,game_asm,project-authored game assembly (original authorship unknown),,\n"
            )
            good_mk = (
                "split:\n\tfind asm -mindepth 1 -maxdepth 1 ! -name sdk ! -name game -exec rm -rf {} +\n"
                "distclean:\n\tfind asm -mindepth 1 -maxdepth 1 ! -name sdk ! -name game -exec rm -rf {} +\n"
            )
            good_yaml = "      - [0x800, hasm, game/sample]\n"
            good_map = " .text          0x80010000        0x8 build/asm/game/sample.o\n"
            rom_data = b"\x00" * 0x800 + b"\x08\x00\xe0\x03\x00\x00\x00\x00"
            (root / "Makefile").write_text(good_mk)
            (root / "config/scus_942.49.yaml").write_text(good_yaml)
            (root / "build/scus_942.49.map").write_text(good_map)
            (root / "SCUS_942.49").write_bytes(rom_data)
            (root / "build/scus_942.49").write_bytes(rom_data)

            fake_syms = {"func_80010000": (0, 8)}
            with patch.object(match_integrity, "_nm_text_symbols", return_value=fake_syms):
                # Happy path
                res = match_integrity.verify_game_asm_entries(root=root, check_git=False)
                self.assertIn(0x80010000, res)

                # Reject filename-only `asm` segment (not `hasm, game/...`)
                (root / "config/scus_942.49.yaml").write_text("      - [0x800, asm, game/sample]\n")
                with self.assertRaises(ValueError):
                    match_integrity.verify_game_asm_entries(root=root, check_git=False)
                (root / "config/scus_942.49.yaml").write_text(good_yaml)

                # Reject Makefile that wipes asm/game on split/distclean
                (root / "Makefile").write_text("split:\n\tfind asm ! -name sdk\ndistclean:\n\tfind asm ! -name sdk\n")
                with self.assertRaises(ValueError):
                    match_integrity.verify_game_asm_entries(root=root, check_git=False)
                (root / "Makefile").write_text(good_mk)

                # Reject linker-map size mismatch
                (root / "build/scus_942.49.map").write_text(
                    " .text          0x80010000        0xc build/asm/game/sample.o\n"
                )
                with self.assertRaises(ValueError):
                    match_integrity.verify_game_asm_entries(root=root, check_git=False)
                (root / "build/scus_942.49.map").write_text(good_map)

                # Reject 1-byte retail mismatch
                (root / "build/scus_942.49").write_bytes(rom_data[:-1] + b"\x01")
                with self.assertRaises(ValueError):
                    match_integrity.verify_game_asm_entries(root=root, check_git=False)

    def test_empty_game_asm_inventory_requires_empty_build_ownership(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            for child in ('docs', 'config', 'build'):
                (root / child).mkdir()
            (root / 'docs/open_function_inventory.csv').write_text('linked_as\n')
            config = root / 'config/scus_942.49.yaml'
            link_map = root / 'build/scus_942.49.map'
            for yaml, linked in (
                    ('      - [0x800, hasm, game/sample]\n', ''),
                    ('', ' .text  0x80010000  0x8 build/asm/game/sample.o\n')):
                with self.subTest(yaml=yaml, linked=linked):
                    config.write_text(yaml)
                    link_map.write_text(linked)
                    with self.assertRaisesRegex(ValueError, 'still configured or linked'):
                        match_integrity.verify_game_asm_entries(root=root)

    def test_verified_sdkfunc_entries_and_zero_c_credit(self):
        verified = match_integrity.verify_sdkfunc_entries()
        self.assertEqual(len(verified), len(extract_sdk_func.SDK_FUNCS))
        self.assertEqual(len(verified), 15)
        self.assertEqual(sum(v["bytes"] for v in verified.values()), 7188)
        # Ensure sdkfunc and sdkobj address sets are completely disjoint.
        sdkobj_addrs = {
            fn["address"]
            for spec in extract_sdk_obj.SDK_OBJECTS.values()
            for fn, _ in extract_sdk_obj.load_receipt_rows(spec)
        }
        self.assertEqual(len(sdkobj_addrs), 67)
        self.assertTrue(set(verified).isdisjoint(sdkobj_addrs))

    def test_all_1231_functions_verified_linked_owners_and_zero_generated_asm(self):
        from collections import Counter
        import re

        with open("docs/reference_audit.csv", newline="") as fh:
            ref_rows = list(csv.DictReader(fh))
        with open("docs/open_function_inventory.csv", newline="") as fh:
            inv_rows = list(csv.DictReader(fh))

        link_map = Path("build/scus_942.49.map").read_text()
        map_sections = [
            (int(a, 16), int(s, 16), obj)
            for a, s, obj in re.findall(
                r"^ +\.\S+(?:[ \t]+|\r?\n[ \t]+)0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)$",
                link_map,
                re.M,
            )
            if int(a, 16) >= 0x80010000 and int(s, 16) > 0
        ]

        seen = {}
        ref_counts = Counter()
        for row in ref_rows:
            addr = int(row["address"], 16)
            size = int(row["bytes"])
            expected_obj = f'build/src/{row["object"]}.o'
            self.assertNotIn(addr, seen)
            seen[addr] = expected_obj
            ref_counts[row["result"]] += 1
            rec = func_index.get(row["function"])
            self.assertIsNotNone(rec, row["function"])
            self.assertEqual((rec["vram"], rec["size"], rec["obj"]), (addr, size, expected_obj))
            self.assertTrue(
                any(sec_a <= addr and addr + size <= sec_a + sec_s and obj == expected_obj
                    for sec_a, sec_s, obj in map_sections),
                f'{row["function"]} ({addr:#x}+{size}) not owned by {expected_obj} in linker map',
            )

        inv_counts = Counter()
        open_c_targets = []
        expected_prefixes = {
            "game_asm": "build/asm/game/",
            "hasm": "build/asm/sdk/",
            "sdkobj": "build/sdkobj/",
            "sdkfunc": "build/sdkfunc/",
        }
        for row in inv_rows:
            addr = int(row["address"], 16)
            size = int(row["bytes"])
            linked_as = row["linked_as"]
            self.assertNotIn(addr, seen)
            self.assertIn(linked_as, expected_prefixes, f"unexpected linked_as={linked_as}")
            inv_counts[linked_as] += 1
            if row["region"] == "game" and "open C target" in row.get("classification", ""):
                open_c_targets.append((row["function"], addr, size, row["draft"]))
            rec = func_index.get(row["function"])
            self.assertIsNotNone(rec, row["function"])
            self.assertEqual((rec["status"], rec["vram"]), (linked_as, addr))
            if linked_as != "hasm":
                self.assertEqual(rec["size"], size)
            self.assertTrue(rec["obj"].startswith(expected_prefixes[linked_as]), rec["obj"])
            seen[addr] = rec["obj"]
            self.assertTrue(
                any(sec_a <= addr and addr + size <= sec_a + sec_s and obj == rec["obj"]
                    for sec_a, sec_s, obj in map_sections),
                f'{row["function"]} ({addr:#x}+{size}) not owned by {rec["obj"]} in linker map',
            )

        self.assertEqual(len(seen), 1231)
        self.assertEqual(ref_counts["exact"], 937)
        self.assertEqual(ref_counts["exact; C + GTE intrinsics (not assembly-free)"], 23)
        self.assertEqual(ref_counts["exact; secondary assembler (not stock ASPSX)"], 66)
        self.assertEqual(ref_counts["excluded by source screen"], 65)
        self.assertEqual(ref_counts["exact; held out (code-generation-only source construct)"], 6)
        self.assertEqual(inv_counts["game_asm"], 0)
        self.assertEqual(inv_counts["hasm"], 49)
        self.assertEqual(inv_counts["sdkobj"], 70)
        self.assertEqual(inv_counts["sdkfunc"], 15)
        self.assertEqual(inv_counts["asm"], 0)
        self.assertEqual(
            sorted(open_c_targets),
            [],
        )
        # Neither routine depends on a generated splat listing or scratch file.
        self.assertFalse(Path("asm/collision_grid_8004a82c.s").exists())
        self.assertFalse(Path("asm/game/collision_grid.s").exists())
        self.assertFalse(Path("asm/mulshift64_800156b8.s").exists())
        for src_name in ("src/collision_grid.c", "src/multiply_shift_rounded64.c"):
            txt = Path(src_name).read_text()
            self.assertNotIn("/tmp/", txt)
            self.assertNotIn("scratch/", txt)


if __name__ == "__main__":
    unittest.main()
