"""Verification tests for the seven retail rotation-matrix helpers (0x80014128-0x80014510).

Entry points executed:
  - Assembled build/scus_942.49 vs unmodified retail SCUS_942.49 across all 7 routines:
    * setIdentityRotationMatrix (0x80014128,  28 B; alias func_80014128)
    * func_80014144             (0x80014144, 416 B; 0 callers)
    * setRotationMatrixX        (0x800142E4, 104 B; alias func_800142E4)
    * setRotationMatrixY        (0x8001434C, 100 B; alias func_8001434C)
    * setRotationMatrixZ        (0x800143B0, 108 B; alias func_800143B0)
    * setRotationMatrixXY       (0x8001441C, 228 B; alias func_8001441C)
    * func_80014500             (0x80014500,  16 B; 0 callers)

Callees hooked:
  - None (all 7 are pure leaf routines referencing retail rcossin_tbl at 0x80081C60).

Comparison basis:
  - Exact byte spans, ELF symbol offsets/sizes, linker-map ownership, PROVIDE aliases,
    untouched matrix pad (+0x12) and translation t[0..2] (+0x14..+0x1F) preservation,
    axis signs for positive and negative angles, incoming GTE IR3 dependency in
    setRotationMatrixXY, observed m[1] register-clobber calculation in func_80014144,
    and 3-register sum behavior in func_80014500.
"""

import re
import subprocess
import unittest

from compare_sdk_rotation import SDK_LIB, compare_rotation
from compare_source_constructs import identity_sites
from compare_tm3_versions import parse_psx_exe
from test_gte_geometry_asm import FullGteVM
from test_gte_scale_boundaries import (
    MipsArithmeticOverflow,
    ROM_BASE,
    ROM_PATH,
    ROOT,
    _s16,
    _s32,
    _u32,
)

BUILT_BIN = ROOT / "build" / "scus_942.49"
BUILT_MAP = ROOT / "build" / "scus_942.49.map"

ROUTINES = (
    ("setIdentityRotationMatrix", "func_80014128", 0x80014128, 0x1C),
    ("buildThreeAngleRotation",   "func_80014144", 0x80014144, 0x1A0),
    ("setRotationMatrixX",        "func_800142E4", 0x800142E4, 0x68),
    ("setRotationMatrixY",        "func_8001434C", 0x8001434C, 0x64),
    ("setRotationMatrixZ",        "func_800143B0", 0x800143B0, 0x6C),
    ("setRotationMatrixXY",       "func_8001441C", 0x8001441C, 0xE4),
    ("sumT3T4T5",                 "func_80014500", 0x80014500, 0x10),
)


@unittest.skipUnless(ROM_PATH.exists() and BUILT_BIN.exists(), "Retail or built binary missing")
class RotationMatricesAsmTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.retail = ROM_PATH.read_bytes()
        cls.built = BUILT_BIN.read_bytes()

    def test_exact_retail_spans_and_seven_symbol_boundaries(self):
        for name, alias, vram, size in ROUTINES:
            off = (vram - 0x80010000) + ROM_BASE
            with self.subTest(routine=name):
                self.assertEqual(self.built[off : off + size], self.retail[off : off + size])

        link_map = BUILT_MAP.read_text()
        for obj, routines in (
            ("src/set_identity_rotation_matrix", ROUTINES[:1]),
            ("src/build_three_angle_rotation", ROUTINES[1:2]),
            ("src/set_rotation_matrix_x", ROUTINES[2:3]),
            ("src/set_rotation_matrix_y", ROUTINES[3:4]),
            ("src/set_rotation_matrix_z", ROUTINES[4:5]),
            ("src/set_rotation_matrix_xy", ROUTINES[5:6]),
            ("src/sum_t3_t4_t5", ROUTINES[6:]),
        ):
            path = f"build/{obj}.o"
            base = routines[0][2]
            size = sum(r[3] for r in routines)
            self.assertRegex(link_map, rf"\.text\s+{base:#x}\s+{size:#x}\s+{re.escape(path)}\b")
            nm = subprocess.check_output(["mipsel-linux-gnu-nm", "-S", path], text=True)
            syms = {name: (int(addr, 16), int(length, 16))
                    for addr, length, name in re.findall(r"^([0-9a-f]+)\s+([0-9a-f]+) T (\w+)$", nm, re.M)}
            self.assertEqual(syms, {name: (addr - base, n) for name, _, addr, n in routines})
        ld_script = (ROOT / "scus_942.49.ld").read_text()
        for name, alias, _, _ in ROUTINES:
            if alias is not None:
                self.assertIn(f"PROVIDE({alias} = {name});", ld_script)

    def _seed_matrix_canary(self, vm, addr):
        # Fill entire 32-byte MATRIX with non-zero canary so we verify pad & t[] are untouched
        for i in range(9):
            vm.w16(addr + 2 * i, 0x1234 + i)
        vm.w16(addr + 0x12, 0xBEEF)
        vm.w32(addr + 0x14, 0x11223344)
        vm.w32(addr + 0x18, 0x55667788)
        vm.w32(addr + 0x1C, 0x99AABBCC)

    def _read_matrix(self, vm, addr):
        m = tuple(_s16(vm.r16(addr + 2 * i)) for i in range(9))
        tail = (vm.r16(addr + 0x12), vm.r32(addr + 0x14), vm.r32(addr + 0x18), vm.r32(addr + 0x1C))
        return m, tail

    def test_inline_identity_writers(self):
        mat = 0x80120000
        for path in (ROM_PATH, BUILT_BIN):
            exe = parse_psx_exe(path)
            vm = FullGteVM(exe.data)
            sites = list(identity_sites(exe))
            self.assertEqual([pc for pc, _, _, _, returns in sites if returns], [0x80014128])
            inline = [site for site in sites if not site[-1]]
            self.assertEqual(len(inline), 13)
            for pc, reg, base, offsets, _ in inline:
                with self.subTest(path=path.name, pc=hex(pc)):
                    self.assertEqual((reg, offsets), (8, (4, 12, 0, 8, 16)))
                    self._seed_matrix_canary(vm, mat)
                    vm.regs = [0] + [0xabcdef00 + i for i in range(1, 32)]
                    vm.regs[base] = mat
                    expected = vm.regs.copy()
                    expected[8] = 4096
                    for addr in range(pc, pc + 24, 4):
                        self.assertIsNone(vm.exec_insn(vm.r32(addr), addr))
                    self.assertEqual(vm.regs, expected)
                    self.assertEqual(self._read_matrix(vm, mat),
                                     ((4096, 0, 0, 0, 4096, 0, 0, 0, 4096),
                                      (0xBEEF, 0x11223344, 0x55667788, 0x99AABBCC)))

    def test_identity_and_single_axis_rotations_preserve_tail(self):
        mat = 0x80120000
        canary_tail = (0xBEEF, 0x11223344, 0x55667788, 0x99AABBCC)

        # setIdentityRotationMatrix: void ($v0 untouched), writes diagonal 4096
        vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
        for vm in (vm_b, vm_r):
            self._seed_matrix_canary(vm, mat)
            vm.regs[2] = 0xCAFEBABE
        ret_b = vm_b.call(0x80014128, mat)
        ret_r = vm_r.call(0x80014128, mat)
        self.assertEqual(_u32(ret_b), 0xCAFEBABE)
        self.assertEqual(_u32(ret_b), _u32(ret_r))
        m_b, tail_b = self._read_matrix(vm_b, mat)
        self.assertEqual(m_b, (4096, 0, 0, 0, 4096, 0, 0, 0, 4096))
        self.assertEqual(tail_b, canary_tail)

        # Single-axis X, Y, Z at +1024 (+90 deg) and -1024 (-90 deg)
        cases = (
            (0x800142E4,  1024, (4096, 0, 0,  0, 0, -4096,  0, 4096, 0)),
            (0x800142E4, -1024, (4096, 0, 0,  0, 0,  4096,  0, -4096, 0)),
            (0x8001434C,  1024, (0, 0, 4096,  0, 4096, 0,  -4096, 0, 0)),
            (0x8001434C, -1024, (0, 0, -4096, 0, 4096, 0,   4096, 0, 0)),
            (0x800143B0,  1024, (0, -4096, 0, 4096, 0, 0,   0, 0, 4096)),
            (0x800143B0, -1024, (0,  4096, 0, -4096, 0, 0,  0, 0, 4096)),
        )
        for vram, angle, expected in cases:
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                self._seed_matrix_canary(vm, mat)
            ret_b = vm_b.call(vram, angle, mat)
            ret_r = vm_r.call(vram, angle, mat)
            self.assertEqual(_u32(ret_b), mat)
            self.assertEqual(_u32(ret_b), _u32(ret_r))
            m_b, tail_b = self._read_matrix(vm_b, mat)
            m_r, tail_r = self._read_matrix(vm_r, mat)
            self.assertEqual(m_b, m_r)
            self.assertEqual(m_b, expected)
            self.assertEqual(tail_b, canary_tail)
            self.assertEqual(tail_r, canary_tail)

    def test_single_axis_absolute_value_traps_before_writing_the_matrix(self):
        mat = 0x80120000
        for name, _, entry, _ in ROUTINES[2:5]:
            for image in (self.built, self.retail):
                with self.subTest(axis=name):
                    vm = FullGteVM(image)
                    self._seed_matrix_canary(vm, mat)
                    before = self._read_matrix(vm, mat)
                    with self.assertRaises(MipsArithmeticOverflow) as trap:
                        vm.call(entry, 0x80000000, mat)
                    self.assertEqual(trap.exception.pc, entry + 0x0c)
                    self.assertEqual(self._read_matrix(vm, mat), before)

    def test_set_rotation_matrix_xy_and_incoming_ir3_dependency(self):
        mat = 0x80120000
        canary_tail = (0xBEEF, 0x11223344, 0x55667788, 0x99AABBCC)
        # x=512 (45 deg), y=512 (45 deg): cosY=2896, sinY=2896 -> incoming IR3 scales twice!
        observed_ir3 = []
        for init_ir3 in (0, 4096):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                self._seed_matrix_canary(vm, mat)
                vm.gte[11] = init_ir3
            ret_b = vm_b.call(0x8001441C, 512, 512, mat)
            ret_r = vm_r.call(0x8001441C, 512, 512, mat)
            self.assertEqual(_u32(ret_b), mat)
            self.assertEqual(_u32(ret_b), _u32(ret_r))
            m_b, tail_b = self._read_matrix(vm_b, mat)
            m_r, tail_r = self._read_matrix(vm_r, mat)
            self.assertEqual(m_b, m_r)
            self.assertEqual(tail_b, canary_tail)
            self.assertEqual(vm_b.gte[11], vm_r.gte[11])
            self.assertEqual(vm_b.gte[27], vm_r.gte[27])
            observed_ir3.append(vm_b.gte[11])
        # Confirm incoming IR3 actually propagates into post-call IR3 (0 vs ~2048)
        self.assertEqual(observed_ir3[0], 0)
        self.assertNotEqual(observed_ir3[1], 0)

    @unittest.skipUnless(SDK_LIB.exists(), "requires PsyQ 4.4 LIBGTE")
    def test_sdk_rotation_first_diverges_at_fourth_gpf(self):
        for image in (self.retail, self.built):
            table, quarter_turn, counts = compare_rotation(image, SDK_LIB, 0x80014144)
            self.assertEqual(table, 0x80081C60)
            self.assertEqual(quarter_turn, (0, -4096))
            self.assertEqual(counts, {((), ()): 178, ((1,), ((4, 1),)): 334})

    def test_func_80014144_m1_clobber_and_func_80014500_sum(self):
        mat = 0x80120000
        canary_tail = (0xBEEF, 0x11223344, 0x55667788, 0x99AABBCC)
        # Choose x=0, y=0, z=1024 (+90 deg):
        # True Rz(+90) would have m[1] = -sinZ*cosY = -4096,
        # but retail clobbers $a1 (cosY) with cosZSinXSinY (= 0), yielding m[1] == 0!
        vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
        for vm in (vm_b, vm_r):
            self._seed_matrix_canary(vm, mat)
        ret_b = vm_b.call(0x80014144, 0, 0, 1024, mat)
        ret_r = vm_r.call(0x80014144, 0, 0, 1024, mat)
        self.assertEqual(_u32(ret_b), mat)
        self.assertEqual(_u32(ret_b), _u32(ret_r))
        m_b, tail_b = self._read_matrix(vm_b, mat)
        m_r, _ = self._read_matrix(vm_r, mat)
        self.assertEqual(m_b, m_r)
        self.assertEqual(tail_b, canary_tail)
        self.assertEqual(m_b[1], 0)  # retail m[1] clobber (not -4096)

        # Also test non-trivial (x=300, y=-500, z=700) against retail
        vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
        for vm in (vm_b, vm_r):
            self._seed_matrix_canary(vm, mat)
        vm_b.call(0x80014144, 300, -500, 700, mat)
        vm_r.call(0x80014144, 300, -500, 700, mat)
        self.assertEqual(self._read_matrix(vm_b, mat), self._read_matrix(vm_r, mat))
        self.assertEqual(vm_b.gte[8:12], vm_r.gte[8:12])
        self.assertEqual(vm_b.gte[25:28], vm_r.gte[25:28])

        # func_80014500: $v0 = $t3 + $t4 + $t5
        vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
        for vm in (vm_b, vm_r):
            vm.regs[11], vm.regs[12], vm.regs[13] = 100, _u32(-25), 50
        ret_b = vm_b.call(0x80014500)
        ret_r = vm_r.call(0x80014500)
        self.assertEqual(ret_b, 125)
        self.assertEqual(ret_b, ret_r)


if __name__ == "__main__":
    unittest.main()
