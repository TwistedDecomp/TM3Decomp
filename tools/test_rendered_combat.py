from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from audit_reference import SYMBOLS, compile_candidate, oracle, reference_bytes

from compare_vehicle_render_prototypes import capture_first_draw, check_image
from retail_combat_replay import ROOT, replay
from retail_render_replay import RenderVM, projection_ratio

RETAIL = ROOT / "SCUS_942.49"
BUILT = ROOT / "build/scus_942.49"
TERRAIN, VEHICLE, BACKGROUND = 0x80010B1C, 0x800255BC, 0x8003E314
PACKETS = {
    1: [787, 793, 803, 803, 795, 800, 798, 829, 835, 837, 834, 837],
    2: [1715, 1724, 1721, 1719, 1718, 1724, 1734, 1738, 1738, 1740, 1741, 1742],
}
LAST_FRAME = {
    1: "5a8380ebca8b2d26ac6ae64dc506364f96357caa5e40b46baa4e4839434ee739",
    2: "b4e022b32857e9efa1701bc7e0389a38c29e6686889f1cd00aed9a404c54bc43",
}


def compile_terrain_draft(image, target):
    listing = subprocess.check_output(["mipsel-linux-gnu-nm", "-g", "-S", ROOT / "build/scus_942.49.elf"],
                                      text=True)
    symbols = {name: int(address, 16) for address, _, _, name in SYMBOLS.findall(listing)}
    symbols["func_80010B1C"] = target
    with tempfile.TemporaryDirectory() as work, patch.object(oracle, "CC1PSX", oracle.compiler_path("4.4")):
        obj = compile_candidate(ROOT / "tools/seeds/func_80010B1C.c", "-O2 -G 8", Path(work))
        return reference_bytes(obj, "func_80010B1C", symbols, image=image)


class RenderedCombatTests(unittest.TestCase):
    @unittest.skipUnless(all(p.exists() for p in (RETAIL, BUILT, ROOT / "WORLDS/HOLLYWD.TER",
                                                  ROOT / "CARS/AUGER.CAR")), "requires both images and assets")
    def test_unreferenced_vehicle_leaves_fail_on_both_matrix_alignments(self):
        observed = []
        for path in (RETAIL, BUILT):
            image = path.read_bytes()
            rows = check_image(image, "Rev 1", capture_first_draw(image))
            observed.append(rows)
            self.assertEqual([r[2] for r in rows], [336, 336, 300, 364, 364, 328, 356, 356, 320])
            self.assertEqual([r[3:6] for r in rows],
                             [("lw", 0x1F80008A, 0), ("lw", 0x1F80008A, 0), ("lw", 0x1F800096, 0)] * 3)
        self.assertEqual(*observed)

    @unittest.skipUnless(all(p.exists() for p in (RETAIL, ROOT / "build/scus_942.49.elf",
                                                  ROOT / "WORLDS/HOLLYWD.TER", ROOT / "CARS/AUGER.CAR",
                                                  oracle.compiler_path("4.4"))), "requires assets and reference toolchain")
    def test_stock_terrain_draft_in_both_viewports(self):
        image = RETAIL.read_bytes()
        target = 0x801E0000
        draft = compile_terrain_draft(image, target)
        self.assertEqual(len(draft), 2572)

        for views in (1, 2):
            runs = []
            for code in (b"", draft):
                vm = RenderVM(image)
                budgets = []
                if code:
                    offset = target & 0x1FFFFF
                    vm.mem[offset:offset + len(code)] = code
                    vm.hooks[TERRAIN] = lambda m: target

                def enter(m):
                    budget = m.r32(m.regs[29] + 16)
                    caller = m.regs[31]
                    def returned(v):
                        budgets.append((budget, v.regs[2]))
                        del v.observers[caller]
                    m.observers[caller] = returned
                vm.observers[TERRAIN] = enter
                frames = replay(vm, views, render=True)
                self.assertEqual(len(budgets), 12 * views)
                self.assertTrue(all(remaining < initial for initial, remaining in budgets))
                runs.append((budgets, frames, vm.submissions))
            self.assertEqual(*runs)

    def test_projection_divider_rounding_and_saturation(self):
        self.assertEqual(projection_ratio(256, 170), 98689)
        self.assertEqual(projection_ratio(256, 0), 0x1FFFF)
        self.assertEqual(projection_ratio(256, 128), 0x1FFFF)
        self.assertEqual(projection_ratio(256, 256), 65536)

    @unittest.skipUnless(all(p.exists() for p in (RETAIL, BUILT, ROOT / "WORLDS/HOLLYWD.TER",
                                                  ROOT / "CARS/AUGER.CAR")), "requires both images and assets")
    def test_twelve_submitted_tables_in_both_modes(self):
        for views in (1, 2):
            with self.subTest(views=views):
                runs = []
                for path in (RETAIL, BUILT):
                    vm = RenderVM(path.read_bytes())
                    frames = replay(vm, views, trace_entries=(TERRAIN, VEHICLE, BACKGROUND), render=True)
                    runs.append((frames, vm.submissions))
                self.assertEqual(*runs)
                frames, tables = runs[0]
                self.assertEqual([t.head for t in tables], [0x800B02CC, 0x8008CB44] * 6)
                self.assertEqual([sum(n for _, n in t.packet_types) for t in tables], PACKETS[views])
                self.assertEqual([t.links for t in tables], [2048 + n for n in PACKETS[views]])
                self.assertEqual(tables[-1].digest, LAST_FRAME[views])
                self.assertEqual(dict(tables[0].packet_types)[0x3C], 463 if views == 1 else 1076)
                for frame in frames:
                    self.assertEqual(dict(frame.visits), {TERRAIN: views, VEHICLE: 2 * views, BACKGROUND: views})
