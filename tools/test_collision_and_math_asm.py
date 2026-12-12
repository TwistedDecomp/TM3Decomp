"""Verification tests for the seven collision and fixed-point math helpers (0x800138A0-0x80013D64).

Entry points executed:
  - Assembled build/scus_942.49 vs unmodified retail SCUS_942.49 across all 7 routines:
    * intersectSegmentWithFace (0x800138A0, 496 B; alias func_800138A0)
    * dotVec32By16             (0x80013A90, 136 B; alias func_80013A90)
    * dotVec32By32             (0x80013B18, 136 B; alias func_80013B18; 0 callers)
    * sqrtQ12                  (0x80013BA0,  96 B; alias func_80013BA0)
    * sqrt64Fixed              (0x80013C00, 132 B; alias func_80013C00)
    * vec32LengthQ12           (0x80013C84, 132 B; alias func_80013C84)
    * vec32Length              (0x80013D08,  92 B; alias func_80013D08)

Callees executed:
  - Real retail func_800624AC (__divdi3) via frameless tail jump from intersectSegmentWithFace.
  - Real built/retail sqrtQ12 and sqrt64Fixed via frameless tail jumps from vec32LengthQ12/vec32Length.

Comparison basis:
  - Exact byte spans, ELF symbol boundaries, linker-map ownership, PROVIDE aliases,
    and retail-vs-built differential execution including boundary cases where natural C
    differs from retail (GTE LZCR leading-sign-bit wrap in sqrtQ12, 64-bit carry &
    half-toward-+inf rounding + trapping `add` opcode in dotVec32By16/32 and vec32LengthQ12,
    high==0 shift-32 masking in sqrt64Fixed, and exact plane/edge/vertex boundaries + GTE
    RT diagonal side effects in intersectSegmentWithFace).
"""

import re
import subprocess
import unittest

from test_gte_geometry_asm import FullGteVM
from test_gte_scale_boundaries import (
    MipsArithmeticOverflow,
    ROM_BASE,
    ROM_PATH,
    ROOT,
    _s32,
    _u32,
)

BUILT_BIN = ROOT / "build" / "scus_942.49"
BUILT_MAP = ROOT / "build" / "scus_942.49.map"

ROUTINES = (
    ("intersectSegmentWithFace", "func_800138A0", 0x800138A0, 0x1F0),
    ("dotVec32By16",             "func_80013A90", 0x80013A90, 0x88),
    ("dotVec32By32",             "func_80013B18", 0x80013B18, 0x88),
    ("sqrtQ12",                  "func_80013BA0", 0x80013BA0, 0x60),
    ("sqrt64Fixed",              "func_80013C00", 0x80013C00, 0x84),
    ("vec32LengthQ12",           "func_80013C84", 0x80013C84, 0x84),
    ("vec32Length",              "func_80013D08", 0x80013D08, 0x5C),
)


@unittest.skipUnless(ROM_PATH.exists() and BUILT_BIN.exists(), "Retail or built binary missing")
class CollisionAndMathAsmTests(unittest.TestCase):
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
        for owner, routines in (
            ("src/intersect_segment_with_face", ROUTINES[:1]),
            ("src/dot_vec32_by16", ROUTINES[1:2]),
            ("src/dot_vec32_by32", ROUTINES[2:3]),
            ("src/sqrt_q12", ROUTINES[3:4]),
            ("src/sqrt64_fixed", ROUTINES[4:5]),
            ("src/vec32_length_q12", ROUTINES[5:6]),
            ("src/vec32_length", ROUTINES[6:]),
        ):
            path = f"build/{owner}.o"
            base = routines[0][2]
            size = sum(r[3] for r in routines)
            self.assertRegex(link_map, rf"\.text\s+{base:#x}\s+{size:#x}\s+{re.escape(path)}\b")
            nm = subprocess.check_output(["mipsel-linux-gnu-nm", "-S", path], text=True)
            symbols = {name: (int(addr, 16), int(n, 16))
                       for addr, n, name in re.findall(r"^([0-9a-f]+)\s+([0-9a-f]+) T (\w+)$", nm, re.M)}
            self.assertEqual(symbols, {name: (addr - base, n) for name, _, addr, n in routines})
        ld_script = (ROOT / "scus_942.49.ld").read_text()
        for name, alias, _, _ in ROUTINES:
            self.assertIn(f"PROVIDE({alias} = {name});", ld_script)

        # Verify trapping signed `add` (funct=0x20, not addu=0x21) in delay slots of
        # dotVec32By16 (+0x84), dotVec32By32 (+0x84), and vec32LengthQ12 (+0x80).
        for vram, exp_word in (
            (0x80013A90 + 0x84, 0x00481020),  # add $v0, $v0, $t0
            (0x80013B18 + 0x84, 0x00481020),  # add $v0, $v0, $t0
            (0x80013C84 + 0x80, 0x00882020),  # add $a0, $a0, $t0
        ):
            off = (vram - 0x80010000) + ROM_BASE
            word = int.from_bytes(self.built[off : off + 4], "little")
            self.assertEqual(word, exp_word)

    def _setup_face(self, vm, face_addr, normal, vertices, edges):
        for i, n in enumerate(normal):
            vm.w32(face_addr + 4 * i, n)
        for i, (x, y, z) in enumerate(vertices):
            base = face_addr + 0x0C + 8 * i
            vm.w16(base + 0, x)
            vm.w16(base + 2, y)
            vm.w16(base + 4, z)
            vm.w16(base + 6, len(vertices) if i == 0 else 0)
        for i, (ex, ey, ez) in enumerate(edges):
            base = face_addr + 0x2C + 8 * i
            vm.w16(base + 0, ex)
            vm.w16(base + 2, ey)
            vm.w16(base + 4, ez)
            vm.w16(base + 6, 0)

    def _setup_segment(self, vm, seg_addr, start, delta):
        for i, s in enumerate(start):
            vm.w32(seg_addr + 4 * i, s)
        for i, d in enumerate(delta):
            vm.w32(seg_addr + 0x0C + 4 * i, d)

    def test_intersect_segment_with_face_boundaries(self):
        face_addr = 0x80120000
        seg_addr = 0x80120100
        # Horizontal quad at y=0, normal=(0, 4096, 0), vertices in [0..100] x [0..100]
        # Edges e[i] = v[(i+1)%4] - v[i] oriented so ((end-v) x (start-v)) . edge >= 0 inside
        normal = (0, 4096, 0)
        verts = ((0, 0, 0), (0, 0, 100), (100, 0, 100), (100, 0, 0))
        edges = ((0, 0, 100), (100, 0, 0), (0, 0, -100), (-100, 0, 0))

        cases = (
            ("center_halfway",       (50, 100, 50),  (0, -200, 0), 2048),
            ("center_one_third",     (50, 100, 50),  (0, -300, 0), 1365),
            ("start_on_plane",       (50, 0, 50),    (0, -100, 0), 0),
            ("end_on_plane",         (50, 100, 50),  (0, -100, 0), 4096),
            ("exact_edge",           (0, 100, 50),   (0, -200, 0), 2048),
            ("exact_vertex",         (100, 100, 100),(0, -200, 0), 2048),
            ("outside_edge_miss",    (-1, 100, 50),  (0, -200, 0), -1),
            ("backface_miss",        (50, -100, 50), (0, 200, 0),  -1),
            ("parallel_miss",        (50, 0, 50),    (10, 0, 0),   -1),
            ("short_of_plane_miss",  (50, 100, 50),  (0, -50, 0),  -1),
            ("past_plane_miss",      (50, -10, 50),  (0, -50, 0),  -1),
        )
        for label, start, delta, expected in cases:
            with self.subTest(case=label):
                vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
                for vm in (vm_b, vm_r):
                    self._setup_face(vm, face_addr, normal, verts, edges)
                    self._setup_segment(vm, seg_addr, start, delta)
                ret_b = vm_b.call(0x800138A0, face_addr, seg_addr)
                ret_r = vm_r.call(0x800138A0, face_addr, seg_addr)
                self.assertEqual(ret_b, ret_r)
                self.assertEqual(ret_b, expected)
                self.assertEqual(vm_b.gte_ctrl[:5], vm_r.gte_ctrl[:5])

        for image in (self.retail, self.built):
            vm = FullGteVM(image)
            self._setup_face(vm, face_addr, normal, verts, edges)
            self._setup_segment(vm, seg_addr, (-0x80000000, 100, 50), (0, -200, 0))
            with self.assertRaises(MipsArithmeticOverflow) as trap:
                vm.call(0x800138A0, face_addr, seg_addr)
            self.assertEqual(trap.exception.pc, 0x80013920)  # vertex.x - start.x

    def test_dot_products_64bit_carry_and_half_toward_pos_inf_rounding(self):
        a_addr = 0x80120000
        b_addr = 0x80120040

        # dotVec32By16: 64-bit cancellation + halfway rounding (+2048->+1, -2048->0, -2049->-1, -6144->-1)
        dot16_cases = (
            ((1000000, -1000000, 1), (4096, 4096, 2048), 1),
            ((1, 0, 0), (-2048, 0, 0), 0),
            ((1, 0, 0), (-2049, 0, 0), -1),
            ((1, 0, 0), (-6144, 0, 0), -1),
            ((2000000, 2000000, 2000000), (4096, 4096, 4096), 6000000),
        )
        for va, vb, expected in dot16_cases:
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                for i, x in enumerate(va):
                    vm.w32(a_addr + 4 * i, x)
                for i, x in enumerate(vb):
                    vm.w16(b_addr + 2 * i, x)
            ret_b = vm_b.call(0x80013A90, a_addr, b_addr)
            ret_r = vm_r.call(0x80013A90, a_addr, b_addr)
            self.assertEqual(ret_b, ret_r)
            self.assertEqual(ret_b, expected)

        # dotVec32By32: large cancellation + 3 * INT_MIN^2 modulo 2^64 wrap -> 0
        dot32_cases = (
            ((0x40000000, -0x40000000, 2048), (4096, 4096, 1), 1),
            ((-0x80000000, -0x80000000, -0x80000000), (-0x80000000, -0x80000000, -0x80000000), 0),
        )
        for va, vb, expected in dot32_cases:
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                for i, x in enumerate(va):
                    vm.w32(a_addr + 4 * i, x)
                for i, x in enumerate(vb):
                    vm.w32(b_addr + 4 * i, x)
            ret_b = vm_b.call(0x80013B18, a_addr, b_addr)
            ret_r = vm_r.call(0x80013B18, a_addr, b_addr)
            self.assertEqual(ret_b, ret_r)
            self.assertEqual(ret_b, expected)

    def test_rounding_overflow_in_the_control_transfer_delay_slot(self):
        a, b = 0x80120000, 0x80120100
        for image in (self.retail, self.built):
            vm = FullGteVM(image)
            for entry, write, stride in ((0x80013A90, vm.w16, 2), (0x80013B18, vm.w32, 4)):
                for i, value in enumerate((0x7fffffff, 1, 0)):
                    vm.w32(a + i * 4, value)
                for i, value in enumerate((4096, 2047, 0)):
                    write(b + i * stride, value)
                self.assertEqual(vm.call(entry, a, b), 0x7fffffff)
                write(b + stride, 2048)
                for z in (0, 1 << 30):
                    # Adding 2^44 to the sum leaves the rounded word and trap unchanged.
                    vm.w32(a + 8, z)
                    write(b + 2 * stride, 1 << 14)
                    with self.assertRaises(MipsArithmeticOverflow) as trap:
                        vm.call(entry, a, b)
                    self.assertEqual(trap.exception.pc, entry + 0x84)
                    self.assertEqual(vm.regs[2], 0x7fffffff)

            for vector in ((2965820, 2178, 63), (5136952, 1792, 54)):
                for i, value in enumerate(vector):
                    vm.w32(a + i * 4, value)
                self.assertEqual(vm.call(0x80013C84, a), 2965820)
                vm.w32(a + 8, vector[2] + 1)
                with self.assertRaises(MipsArithmeticOverflow) as trap:
                    vm.call(0x80013C84, a)
                self.assertEqual(trap.exception.pc, 0x80013D04)
                self.assertEqual(vm.regs[4], 0x7fffffff)

    def test_vec32_length_tail_calls_pass_sum_of_squares_without_a_new_frame(self):
        vector_addr = 0x80120000
        vectors = ((0, 0, 0), (32, 32, 0), (65535, 65535, 65535),
                   (-0x80000000, -0x80000000, -0x80000000), (2965820, 2178, 63))
        for image in (self.retail, self.built):
            vm = FullGteVM(image)
            calls = []

            def capture_call(name, machine):
                calls.append((name, tuple(machine.regs[4:7])))
                self.assertEqual(machine.regs[29], 0x801F0000)
                self.assertEqual(machine.regs[31], 0x80000000)
                return machine.regs[31]

            vm.hooks[0x80013BA0] = lambda m: capture_call("sqrtQ12", m)
            vm.hooks[0x80013C00] = lambda m: capture_call("sqrt64Fixed", m)
            for vector in vectors:
                for i, component in enumerate(vector):
                    vm.w32(vector_addr + 4 * i, component)
                total = sum(component * component for component in vector)
                vm.call(0x80013D08, vector_addr)
                self.assertEqual(calls.pop(), ("sqrt64Fixed", (total >> 32, _u32(total), 0)))
                vm.call(0x80013C84, vector_addr)
                name, args = calls.pop()
                self.assertEqual((name, args[:2]), ("sqrtQ12", (_u32((total + 2048) >> 12), 12)))

    def test_sqrt_and_vec32_length_lzcr_and_discontinuity_boundaries(self):
        # sqrtQ12: normal + GTE LZCR leading-sign-bit wrap (0xC0000000 -> 0, 0xFFFFFFFF -> 63)
        for val, expected in (
            (0, 0),
            (1, 64),
            (4096, 4096),
            (0x40000000, 0x200000),
            (0xC0000000, 0),
            (0xFFFFFFFF, 63),
        ):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            ret_b = vm_b.call(0x80013BA0, val, 12)
            ret_r = vm_r.call(0x80013BA0, val, 12)
            self.assertEqual(ret_b, ret_r)
            self.assertEqual(ret_b, expected)

        # sqrt64Fixed: high == 0 (LZCR == 32, shift 32 masked to 0), nonzero high, frac 0/12
        for hi, lo, frac, expected in (
            (0, 0, 0, 0),
            (0, 250000, 0, 500),
            (0, 0xFFFFFFFF, 0, 65535),
            (1, 0, 0, 65536),
            (0x100, 0, 0, 1048576),
            (0, 4096, 12, 4096),
        ):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            ret_b = vm_b.call(0x80013C00, hi, lo, frac)
            ret_r = vm_r.call(0x80013C00, hi, lo, frac)
            self.assertEqual(ret_b, ret_r)
            self.assertEqual(ret_b, expected)

        # vec32LengthQ12: S < 2048 -> 0, S == 2048 -> 64 jump, |v| == 4194304 wraps to 0
        v_addr = 0x80120000
        for vec, expected in (
            ((30, 20, 0), 0),          # S = 1300 < 2048 -> rounds to 0
            ((32, 32, 0), 64),         # S = 2048 -> rounds to 1 -> sqrtQ12(1) = 64
            ((300, -400, 0), 500),     # S = 250000 -> S_q12 = 61 -> floor(64*sqrt(61)) = 499? Let's verify exact retail
            ((4194304, 0, 0), 0),      # S_q12 wraps to 0
        ):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                for i, c in enumerate(vec):
                    vm.w32(v_addr + 4 * i, c)
            ret_b = vm_b.call(0x80013C84, v_addr)
            ret_r = vm_r.call(0x80013C84, v_addr)
            self.assertEqual(ret_b, ret_r)
            if vec == (300, -400, 0):
                self.assertEqual(ret_b, 499)
            else:
                self.assertEqual(ret_b, expected)

        # vec32Length: exact floor(sqrt(x^2 + y^2 + z^2)) including > 32-bit sum of squares
        for vec, expected in (
            ((0, 0, 0), 0),
            ((30, 20, 0), 36),
            ((300, -400, 0), 500),
            ((100000, 100000, 100000), 173205),
        ):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                for i, c in enumerate(vec):
                    vm.w32(v_addr + 4 * i, c)
            ret_b = vm_b.call(0x80013D08, v_addr)
            ret_r = vm_r.call(0x80013D08, v_addr)
            self.assertEqual(ret_b, ret_r)
            self.assertEqual(ret_b, expected)


if __name__ == "__main__":
    unittest.main()
