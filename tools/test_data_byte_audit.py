"""Regression tests for 655,360-byte on-disk reconciliation (tools/data_byte_audit.py)."""

import csv
import math
import struct
import subprocess
import unittest
from pathlib import Path

import data_byte_audit
import audit_runtime_storage

ROOT = data_byte_audit.ROOT
CSV_PATH = ROOT / "docs" / "data_byte_baseline.csv"


@unittest.skipUnless(
    (ROOT / "SCUS_942.49").exists() and (ROOT / "build" / "scus_942.49").exists(),
    "SCUS_942.49 or built artifacts not present",
)
class DataByteAuditTests(unittest.TestCase):
    def test_exact_655360_byte_reconciliation_and_zero_unresolved(self):
        res = data_byte_audit.reconcile(ROOT)
        self.assertEqual(res["unresolved"], [])
        self.assertEqual(sum(s["bytes"] for s in res["slices"]), 655360)
        m = res["meta"]
        self.assertEqual(m["text_len"], 357652)
        self.assertEqual(res["total_fn_bytes"], 356804)
        self.assertEqual(res["text_pad_bytes"], 848)
        self.assertEqual(m["data_len"], 132968)
        self.assertEqual(m["rdata_len"], 6212)
        self.assertEqual(m["sdata_len"], 1528)
        self.assertEqual(res["init_data"]["total"], 140708)
        self.assertEqual(m["sbss_len"], 592)
        self.assertEqual(m["bss_len"], 323520)
        self.assertEqual(m["total_runtime_bss"], 324112)
        self.assertEqual(m["loaded_zero_pad_len"], 760)
        self.assertEqual(m["post_tsize_pad_len"], 153600)

    def test_shared_runtime_storage_matches_linked_objects(self):
        names, owners, sizes = audit_runtime_storage.verify()
        self.assertEqual((names, owners), (107, 68))
        self.assertEqual(sizes, {"NOLOAD": 308912, "file zeros": 2468})

    def test_baseline_csv_matches_live_build_ranges(self):
        res = data_byte_audit.reconcile(ROOT)
        with open(CSV_PATH, newline="") as fh:
            rows = list(csv.DictReader(fh))
        self.assertEqual(len(rows), len(res["non_fn_slices"]))
        for row, sl in zip(rows, res["non_fn_slices"]):
            self.assertEqual(int(row["rom_start"], 16), sl["rom_start"])
            self.assertEqual(int(row["rom_end"], 16), sl["rom_end"])
            self.assertEqual(int(row["bytes"]), sl["bytes"])
            self.assertEqual(row["retail_region"], sl["retail_region"])
            self.assertEqual(row["map_section"], sl["map_section"])
            self.assertEqual(row["origin_class"], sl["origin_class"])
            self.assertEqual(row["object"], sl["object"])

    def test_terrain_visibility_and_alignment_owners(self):
        result = data_byte_audit.reconcile(ROOT)
        spans = [(s["vram_start"], s["vram_end"], s["object"])
                 for s in result["non_fn_slices"]
                 if s["vram_start"] < 0x8007B918 and s["vram_end"] > 0x80067514]
        self.assertEqual(spans, [
            (0x80067514, 0x80067715, "build/src/terrain_yaw_angles.o"),
            (0x80067715, 0x80067718, "*fill*"),
            (0x80067718, 0x8007B918, "build/src/terrain_tile_visit_orders.o"),
        ])
        nm = subprocess.check_output(["mipsel-linux-gnu-nm", str(ROOT / "build/scus_942.49.elf")],
                                     text=True)
        for addr, name in [(0x80067514, "terrainYawAngles"), (0x80067718, "terrainTileVisitOrders")]:
            self.assertRegex(nm, rf"(?m)^{addr:08x} \w {name}$")
            self.assertRegex(nm, rf"(?m)^{addr:08x} \w D_{addr:08X}$")

    def test_vector_norm_inv_sqrt_table_ownership_and_values(self):
        res = data_byte_audit.reconcile(ROOT)
        matches = [
            s for s in res["non_fn_slices"]
            if s["object"] == "build/src/vector_norm_table.o"
        ]
        self.assertEqual(len(matches), 1)
        sl = matches[0]
        self.assertEqual((sl["vram_start"], sl["vram_end"], sl["bytes"]), (0x8007DD58, 0x8007DED8, 384))
        self.assertEqual((sl["retail_region"], sl["origin_class"]), (".data", "maintained_c"))

        # Confirm symbol is in .data in object file and at exact VRAM 0x8007DD58 in linked ELF
        nm_obj = subprocess.run(
            ["mipsel-linux-gnu-nm", str(ROOT / "build" / "src" / "vector_norm_table.o")],
            check=True,
            capture_output=True,
            text=True,
        ).stdout
        self.assertRegex(nm_obj, r"(?m)^00000000 D vectorNormInvSqrtTable$")
        nm_elf = subprocess.run(
            ["mipsel-linux-gnu-nm", str(ROOT / "build" / "scus_942.49.elf")],
            check=True,
            capture_output=True,
            text=True,
        ).stdout
        self.assertRegex(nm_elf, r"(?m)^8007dd58 [DT] vectorNormInvSqrtTable$")
        neighbors = [
            s for s in res["non_fn_slices"]
            if s["vram_end"] == 0x8007DD58 or s["vram_start"] == 0x8007DED8
        ]
        self.assertEqual(
            [(n["vram_start"], n["vram_end"], n["object"]) for n in neighbors],
            [
                (0x8007DB40, 0x8007DD58, "build/src/vehicle_drive_settings.o"),
                (0x8007DED8, 0x8007DF50, "build/src/vehicle_contact_tables.o"),
            ],
        )

        # Confirm exact bytes, formula floor(4096 * sqrt(64 / (64 + i))), and PsyQ LIBGTE::MSC02 identity
        rom = (ROOT / "SCUS_942.49").read_bytes()
        built = (ROOT / "build" / "scus_942.49").read_bytes()
        raw = built[sl["rom_start"] : sl["rom_end"]]
        self.assertEqual(raw, rom[sl["rom_start"] : sl["rom_end"]])
        vals = struct.unpack("<192h", raw)
        for i, v in enumerate(vals):
            self.assertEqual(v, int(math.floor(4096.0 * math.sqrt(64.0 / (64.0 + i)))))
        libgte44 = ROOT / "tools" / "psyq_lib" / "4.4" / "libgte.lib"
        if libgte44.is_file():
            self.assertIn(raw, libgte44.read_bytes())

    def test_vehicle_special_handlers_ownership_and_relocs(self):
        res = data_byte_audit.reconcile(ROOT)
        matches = [
            s for s in res["non_fn_slices"]
            if s["object"] == "build/src/vehicle_special_handlers.o"
        ]
        self.assertEqual(len(matches), 1)
        sl = matches[0]
        self.assertEqual((sl["vram_start"], sl["vram_end"], sl["bytes"]), (0x8007E4D8, 0x8007E518, 64))
        self.assertEqual((sl["retail_region"], sl["origin_class"]), (".data", "maintained_c"))

        nm_obj = subprocess.run(
            ["mipsel-linux-gnu-nm", str(ROOT / "build" / "src" / "vehicle_special_handlers.o")],
            check=True,
            capture_output=True,
            text=True,
        ).stdout
        self.assertRegex(nm_obj, r"(?m)^00000000 D vehicleSpecialHandlers$")
        nm_elf = subprocess.run(
            ["mipsel-linux-gnu-nm", str(ROOT / "build" / "scus_942.49.elf")],
            check=True,
            capture_output=True,
            text=True,
        ).stdout
        self.assertRegex(nm_elf, r"(?m)^8007e4d8 [DT] vehicleSpecialHandlers$")

        # Verify all 16 entries are symbolic R_MIPS_32 relocations to real C handlers
        relocs = subprocess.run(
            ["mipsel-linux-gnu-readelf", "-r", "-W", str(ROOT / "build" / "src" / "vehicle_special_handlers.o")],
            check=True,
            capture_output=True,
            text=True,
        ).stdout
        expected_handlers = [
            "activateVehicleDrill",
            "spawnVehicleEffects",
            "spawnGroundVortexSpecial",
            "fireFlameStreamSpecial",
            "fireSpinningHomingSpecial",
            "fireHeavyBoltSpecial",
            "accelerateVehicleContacts",
            "fireQuadVolleySpecial",
            "spawnElectricArcSpecial",
            "fireArcingBlastSpecial",
            "fireGhostMissileSpecial",
            "fireSweetToothSpecial",
            "fireSonicWaveSpecial",
            "fireTriColorSpecial",
            "fireFreezeFlameSpecial",
            "fireTripleSpreadSpecial",
        ]
        actual = []
        for line in relocs.splitlines():
            parts = line.split()
            if len(parts) >= 5 and parts[2] == "R_MIPS_32":
                actual.append((int(parts[0], 16), parts[4]))
        self.assertEqual(actual, [(i * 4, name) for i, name in enumerate(expected_handlers)])

        neighbors = [
            s for s in res["non_fn_slices"]
            if s["vram_end"] == 0x8007E4D8 or s["vram_start"] == 0x8007E518
        ]
        self.assertEqual(
            [(n["vram_start"], n["vram_end"], n["object"]) for n in neighbors],
            [
                (0x8007E238, 0x8007E4D8, "build/src/projectile_definitions.o"),
                (0x8007E518, 0x8007E538, "build/src/frame_render_data.o"),
            ],
        )

        rom = (ROOT / "SCUS_942.49").read_bytes()
        built = (ROOT / "build" / "scus_942.49").read_bytes()
        self.assertEqual(built[sl["rom_start"] : sl["rom_end"]], rom[sl["rom_start"] : sl["rom_end"]])

    def test_camera_view_tables_ownership_and_values(self):
        res = data_byte_audit.reconcile(ROOT)
        matches = [
            s for s in res["non_fn_slices"]
            if s["object"] == "build/src/camera_view_tables.o"
        ]
        self.assertEqual(len(matches), 1)
        sl = matches[0]
        self.assertEqual((sl["vram_start"], sl["vram_end"], sl["bytes"]), (0x8007E99C, 0x8007E9B4, 24))
        self.assertEqual((sl["retail_region"], sl["origin_class"]), (".data", "maintained_c"))

        nm_obj = subprocess.run(
            ["mipsel-linux-gnu-nm", str(ROOT / "build" / "src" / "camera_view_tables.o")],
            check=True,
            capture_output=True,
            text=True,
        ).stdout
        self.assertRegex(nm_obj, r"(?m)^00000000 D D_8007E99C$")
        self.assertRegex(nm_obj, r"(?m)^0000000c D D_8007E9A8$")
        nm_elf = subprocess.run(
            ["mipsel-linux-gnu-nm", str(ROOT / "build" / "scus_942.49.elf")],
            check=True,
            capture_output=True,
            text=True,
        ).stdout
        self.assertRegex(nm_elf, r"(?m)^8007e99c [DT] D_8007E99C$")
        self.assertRegex(nm_elf, r"(?m)^8007e9a8 [DT] D_8007E9A8$")

        neighbors = [
            s for s in res["non_fn_slices"]
            if s["vram_end"] == 0x8007E99C or s["vram_start"] == 0x8007E9B4
        ]
        self.assertEqual(
            [(n["vram_start"], n["vram_end"], n["object"]) for n in neighbors],
            [
                (0x8007E86C, 0x8007E99C, "build/src/controller_rumble_presets.o"),
                (0x8007E9B4, 0x8007E9E0, "build/src/frame_render_data.o"),
            ],
        )

        rom = (ROOT / "SCUS_942.49").read_bytes()
        built = (ROOT / "build" / "scus_942.49").read_bytes()
        raw = built[sl["rom_start"] : sl["rom_end"]]
        self.assertEqual(raw, rom[sl["rom_start"] : sl["rom_end"]])
        self.assertEqual(struct.unpack("<6h", raw[:12]), (92, 160, 200, 270, 640, 0))
        self.assertEqual(struct.unpack("<6h", raw[12:24]), (340, 520, 580, 640, 768, 0))

    def test_weapon_companion_data_and_bss_tables(self):
        res = data_byte_audit.reconcile(ROOT)
        by_obj = {}
        for s in res["non_fn_slices"]:
            by_obj.setdefault(s["object"], []).append(s)

        # Initialized .data tables (+1,056 B recovered): weaponDefinitions, projectileDefinitions, vehicleRosterNames
        wd = by_obj["build/src/weapon_definitions.o"][0]
        self.assertEqual((wd["vram_start"], wd["vram_end"], wd["bytes"]), (0x8007E0F8, 0x8007E238, 320))
        self.assertEqual((wd["retail_region"], wd["origin_class"]), (".data", "maintained_c"))

        pd = by_obj["build/src/projectile_definitions.o"][0]
        self.assertEqual((pd["vram_start"], pd["vram_end"], pd["bytes"]), (0x8007E238, 0x8007E4D8, 672))
        self.assertEqual((pd["retail_region"], pd["origin_class"]), (".data", "maintained_c"))

        rn = by_obj["build/src/vehicle_roster_names.o"][0]
        self.assertEqual((rn["vram_start"], rn["vram_end"], rn["bytes"]), (0x8007FE54, 0x8007FE94, 64))
        self.assertEqual((rn["retail_region"], rn["origin_class"]), (".data", "maintained_c"))

        # Runtime .bss companion tables (5 x 64 B = 320 B in post_tsize_zero_pad; 0 init_data bytes)
        bss_slices = by_obj["build/src/vehicle_special_tables.o"]
        self.assertEqual(
            [(s["vram_start"], s["vram_end"], s["bytes"], s["retail_region"], s["origin_class"]) for s in bss_slices],
            [
                (0x8008A530, 0x8008A570, 64, "post_tsize_zero_pad", "maintained_c"),
                (0x8008A6D8, 0x8008A718, 64, "post_tsize_zero_pad", "maintained_c"),
                (0x8008A850, 0x8008A890, 64, "post_tsize_zero_pad", "maintained_c"),
                (0x8008A8C0, 0x8008A900, 64, "post_tsize_zero_pad", "maintained_c"),
                (0x8008A9D8, 0x8008AA18, 64, "post_tsize_zero_pad", "maintained_c"),
            ],
        )

        # Confirm maintained C init data count includes only initialized .data/.rdata/.sdata
        self.assertEqual(res["init_data"]["maintained_c"], 109291)
        icon, = [s for s in res["slices"] if s["object"] == "build/src/save_card_icon.o"]
        self.assertEqual((icon["bytes"], icon["origin_class"]), (416, "retail_derived_split"))


if __name__ == "__main__":
    unittest.main()
