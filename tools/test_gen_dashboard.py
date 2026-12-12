"""Regression tests for tools/gen_dashboard.py game coverage and byte-match metrics."""

import csv
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DASHBOARD_HTML = ROOT / "docs" / "dashboard" / "index.html"
GAME_END_VRAM = 0x8005650C


@unittest.skipUnless(
    (ROOT / "build" / "scus_942.49.map").is_file()
    and (ROOT / "SCUS_942.49").is_file(),
    "built map or retail binary not present",
)
class GenDashboardTests(unittest.TestCase):
    def test_dashboard_primary_game_metric_and_separate_measures(self):
        subprocess.run(
            [sys.executable, str(ROOT / "tools" / "gen_dashboard.py")],
            cwd=ROOT,
            check=True,
            capture_output=True,
            text=True,
        )
        html_text = DASHBOARD_HTML.read_text()

        # Recompute expected game/SDK totals independently from the ledgers
        with open(ROOT / "docs" / "reference_audit.csv", newline="") as fh:
            ref_rows = list(csv.DictReader(fh))
        with open(ROOT / "docs" / "open_function_inventory.csv", newline="") as fh:
            inv_rows = list(csv.DictReader(fh))
        with open(ROOT / "docs" / "mixed_source_audit.csv", newline="") as fh:
            mix_rows = list(csv.DictReader(fh))

        game_plain = sum(
            1 for r in ref_rows
            if int(r["address"], 16) < GAME_END_VRAM and r["result"] == "exact"
        )
        game_gte = sum(
            1 for r in ref_rows
            if int(r["address"], 16) < GAME_END_VRAM
            and r["result"].startswith("exact; C + GTE")
        )
        game_held = sum(
            1 for r in ref_rows
            if int(r["address"], 16) < GAME_END_VRAM
            and r["result"].startswith("exact; held out")
        )
        game_mixed = sum(
            1 for r in mix_rows
            if int(r["address"], 16) < GAME_END_VRAM and r["result"] == "exact"
        )
        game_asm = sum(
            1 for r in inv_rows
            if int(r["address"], 16) < GAME_END_VRAM and r["linked_as"] == "game_asm"
        )
        game_disasm = sum(
            1 for r in inv_rows
            if int(r["address"], 16) < GAME_END_VRAM and r["linked_as"] == "asm"
        )
        game_matched = game_plain + game_gte
        game_total = game_matched + game_asm + game_mixed + game_held + game_disasm

        self.assertEqual((game_plain, game_gte, game_matched, game_total), (711, 23, 734, 804))
        self.assertEqual((game_asm, game_mixed, game_held, game_disasm), (0, 65, 5, 0))

        game_covered = game_matched + game_mixed + game_held
        self.assertEqual(game_covered, game_total)
        self.assertIn(f"<strong>100%</strong> &middot; {game_covered} of {game_total} functions", html_text)
        self.assertIn(
            f'aria-label="Game functions with C source" value="{game_covered}" max="{game_total}"',
            html_text,
        )
        file_size = (ROOT / "SCUS_942.49").stat().st_size
        self.assertIn(f"100% byte match.</strong> All {file_size:,} bytes", html_text)
        readme = (ROOT / "README.md").read_text()
        self.assertIn(f"**100%** | {game_covered} of {game_total} functions", readme)
        self.assertIn(f"**100%** | {file_size:,} of {file_size:,} bytes", readme)

        self.assertIn(f"{game_matched} of {game_total} game functions ({game_matched/game_total:.1%}", html_text)
        self.assertIn(f"{game_plain} compile from plain C and {game_gte} use", html_text)

        # Separate measures kept explicitly distinct
        self.assertIn("1,231 / 1,231 build without generated function disassembly.", html_text)
        self.assertIn("Strict Plain C &middot; Game", html_text)
        self.assertIn("Mixed C and Inline Assembly", html_text)
        self.assertIn(f">{game_mixed} mixed functions</a>", html_text)
        self.assertIn("mixed-source collision grid matches all 80 retail words", html_text)
        self.assertIn("Held-Out Byte-Exact C", html_text)
        self.assertIn("SDK &amp; Runtime Functions", html_text)
        self.assertIn("427 / 1,231", html_text)
        self.assertIn("Initialized data", html_text)
        with (ROOT / "docs/data_byte_baseline.csv").open(newline="") as fh:
            initialized = [r for r in csv.DictReader(fh) if r["retail_region"] in (".data", ".rdata", ".sdata")]
        for origin, description in [("maintained_c", "defined in C"), ("retail_derived_split", "extracted from retail")]:
            count = sum(int(r["bytes"]) for r in initialized if r["origin_class"] == origin)
            self.assertIn(f"{count:,} B {description}", html_text)
        self.assertIn("324,112 B, 0 extra on-disk bytes", html_text)


if __name__ == "__main__":
    unittest.main()
