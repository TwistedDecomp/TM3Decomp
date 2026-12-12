"""Verification tests for the fifteen linked GTE geometry helpers (0x80013D64-0x80014128).

Entry points executed:
  - Linked build/scus_942.49 (fifteen mixed-source helpers) vs unmodified retail SCUS_942.49 across all 15 routines:
    * gteVecLength              (0x80013D64, 48 B; alias func_80013D64)
    * func_80013D94             (0x80013D94, 48 B; 0 callers)
    * gteRotateVec16To32        (0x80013DC4, 40 B; alias func_80013DC4)
    * func_80013DEC             (0x80013DEC, 52 B; 0 callers)
    * gteDotVec16               (0x80013E20, 60 B; alias func_80013E20)
    * gteDotVec16Q12            (0x80013E5C, 60 B; alias func_80013E5C)
    * gteVecLengthSq            (0x80013E98, 48 B; alias func_80013E98)
    * gteCrossVec16Q12          (0x80013EC8, 88 B; alias func_80013EC8)
    * func_80013F20             (0x80013F20, 88 B; 0 callers)
    * gteScaleVec16To32         (0x80013F78, 60 B; alias func_80013F78)
    * gteScaleVec16To32Q12      (0x80013FB4, 60 B; alias func_80013FB4)
    * gteScaleVec16To16Q12      (0x80013FF0, 72 B; alias func_80013FF0)
    * func_80014038             (0x80014038, 72 B; 0 callers)
    * gteAddScaledVec16To32Q12  (0x80014080, 72 B; alias func_80014080)
    * gteAddScaledVec16To16Q12  (0x800140C8, 96 B; alias func_800140C8)

Callees executed:
  - Real retail SquareRoot0 (0x8005B21C) and SquareRoot12 (0x8005B248) via tail jumps.

Comparison basis:
  - Compares assembled build/scus_942.49 bytes per routine, ELF/linker-map boundaries,
    PROVIDE aliases, output vectors, return values (including unused $v0 output-pointer
    returns in gteRotateVec16To32, func_80013DEC, gteScaleVec16*, and gteAddScaledVec16*),
    and observable GTE register side effects against unmodified retail SCUS_942.49 and
    independent GTE arithmetic expectations.
"""

import random
import re
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import audit_reference
from test_gte_scale_boundaries import (
    MipsGteVM,
    ROM_BASE,
    ROM_PATH,
    ROOT,
    _s16,
    _s32,
    _u32,
)

BUILT_BIN = ROOT / "build" / "scus_942.49"
BUILT_MAP = ROOT / "build" / "scus_942.49.map"

# (symbol_name, provide_alias_or_None, vram, size)
ROUTINES = (
    ("gteVecLength",             "func_80013D64", 0x80013D64, 0x30),
    ("gteVecLengthQ12",          "func_80013D94", 0x80013D94, 0x30),
    ("gteRotateVec16To32",       "func_80013DC4", 0x80013DC4, 0x28),
    ("gteRotateVec16To16",       "func_80013DEC", 0x80013DEC, 0x34),
    ("gteDotVec16",              "func_80013E20", 0x80013E20, 0x3C),
    ("gteDotVec16Q12",           "func_80013E5C", 0x80013E5C, 0x3C),
    ("gteVecLengthSq",           "func_80013E98", 0x80013E98, 0x30),
    ("gteCrossVec16Q12",         "func_80013EC8", 0x80013EC8, 0x58),
    ("gteCrossVec16",            "func_80013F20", 0x80013F20, 0x58),
    ("gteScaleVec16To32",        "func_80013F78", 0x80013F78, 0x3C),
    ("gteScaleVec16To32Q12",     "func_80013FB4", 0x80013FB4, 0x3C),
    ("gteScaleVec16To16Q12",     "func_80013FF0", 0x80013FF0, 0x48),
    ("gteAddScaledVec16To32",    "func_80014038", 0x80014038, 0x48),
    ("gteAddScaledVec16To32Q12", "func_80014080", 0x80014080, 0x48),
    ("gteAddScaledVec16To16Q12", "func_800140C8", 0x800140C8, 0x60),
)


class FullGteVM(MipsGteVM):
    """Extends MipsGteVM with GTE control registers, MVMVA (RTV0), and OP."""

    def __init__(self, image_bytes):
        super().__init__(image_bytes)
        self.gte_ctrl = [0] * 32

    def _rot_matrix(self):
        c = self.gte_ctrl
        return (
            (_s16(c[0]), _s16(c[0] >> 16), _s16(c[1])),
            (_s16(c[1] >> 16), _s16(c[2]), _s16(c[2] >> 16)),
            (_s16(c[3]), _s16(c[3] >> 16), _s16(c[4])),
        )

    def _v0(self):
        return (
            _s16(self.gte[0]),
            _s16(self.gte[0] >> 16),
            _s16(self.gte[1]),
        )

    def exec_insn(self, insn, pc):
        op = (insn >> 26) & 0x3F
        rs = (insn >> 21) & 0x1F
        rt = (insn >> 16) & 0x1F
        rd = (insn >> 11) & 0x1F
        if op == 0x12:
            if rs == 2:  # cfc2
                self.regs[rt] = _u32(self.gte_ctrl[rd])
                self.regs[0] = 0
                return None
            if rs == 6:  # ctc2
                self.gte_ctrl[rd] = _u32(self.regs[rt])
                return None
            fn = insn & 0x3F
            if fn == 0x12:  # mvmva
                sf = 12 if ((insn >> 19) & 1) else 0
                mx = (insn >> 17) & 3
                v_sel = (insn >> 15) & 3
                cv = (insn >> 13) & 3
                lm = (insn >> 10) & 1
                if mx != 0 or v_sel != 0 or cv != 3:
                    raise ValueError(f"Unsupported MVMVA variant {insn:#x}")
                rot = self._rot_matrix()
                vx, vy, vz = self._v0()
                lo_lim = 0 if lm else -32768
                for i in range(3):
                    m = (rot[i][0] * vx + rot[i][1] * vy + rot[i][2] * vz) >> sf
                    self.gte[25 + i] = _s32(m)
                    self.gte[9 + i] = max(lo_lim, min(32767, m))
                return None
            if fn == 0x0C:  # op (outer product)
                sf = 12 if ((insn >> 19) & 1) else 0
                lm = (insn >> 10) & 1
                rot = self._rot_matrix()
                d1, d2, d3 = rot[0][0], rot[1][1], rot[2][2]
                ir1, ir2, ir3 = self.gte[9], self.gte[10], self.gte[11]
                lo_lim = 0 if lm else -32768
                macs = (
                    (ir3 * d2 - ir2 * d3) >> sf,
                    (ir1 * d3 - ir3 * d1) >> sf,
                    (ir2 * d1 - ir1 * d2) >> sf,
                )
                for i, m in enumerate(macs):
                    self.gte[25 + i] = _s32(m)
                    self.gte[9 + i] = max(lo_lim, min(32767, m))
                return None
        return super().exec_insn(insn, pc)


@unittest.skipUnless(ROM_PATH.exists() and BUILT_BIN.exists(), "Retail or built binary missing")
class GteGeometryAsmTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.retail = ROM_PATH.read_bytes()
        cls.built = BUILT_BIN.read_bytes()

    def test_compiled_squared_length_draft(self):
        compiler = audit_reference.oracle.compiler_path("4.4")
        if not all(path.exists() for path in (compiler, audit_reference.oracle.ASPSX, audit_reference.oracle.WIBO)):
            self.skipTest("requires the stock PsyQ 4.4 compiler and assembler")
        entry = 0x80013E98
        source = ROOT / "tools/seeds/func_80013E98.c"
        with tempfile.TemporaryDirectory() as work, patch.object(audit_reference.oracle, "CC1PSX", compiler):
            obj = audit_reference.compile_candidate(source, "-O2 -G 8", Path(work))
            body = audit_reference.reference_bytes(obj, "gteVecLengthSq", {"gteVecLengthSq": entry})
        self.assertEqual(len(body), 48)
        # Only the two MAC temporaries may vary. Each add must use the register
        # written by its corresponding mfc2. This also accepts a future exact match.
        original = struct.unpack_from("<12I", self.retail, ROM_BASE + entry - 0x80010000)
        compiled = struct.unpack("<12I", body)
        for index, (got, want) in enumerate(zip(compiled, original)):
            mask = 0x001f0000 if index in (7, 8, 9, 11) else 0
            self.assertEqual(got & ~mask, want & ~mask, f"instruction at +{4 * index:#x}")
        for read, add in ((7, 9), (8, 11)):
            self.assertEqual((compiled[read] >> 16) & 31, (compiled[add] >> 16) & 31)
        retail, draft = FullGteVM(self.retail), FullGteVM(self.retail)
        offset = draft._off(entry)
        draft.mem[offset:offset + len(body)] = body

        rng = random.Random(entry)
        vectors = [(0, 0, 0), (300, -400, 1200), (-32768,) * 3,
                   (0xA5A58000, 0xFFFF7FFF, 0x8000FFFF)]
        vectors.extend(tuple(rng.getrandbits(32) for _ in range(3)) for _ in range(1024))
        address = 0x80120000
        for vector in vectors:
            data = [rng.getrandbits(32) for _ in range(32)]
            control = [rng.getrandbits(32) for _ in range(32)]
            expected = _s32(sum(_s16(component) ** 2 for component in vector))
            with self.subTest(vector=vector):
                for vm in (retail, draft):
                    vm.gte[:] = data
                    vm.gte_ctrl[:] = control
                    self._write_vec32(vm, address, vector)
                    self.assertEqual(vm.call(entry, address), expected)
                self.assertEqual(draft.gte, retail.gte)
                self.assertEqual(draft.gte_ctrl, retail.gte_ctrl)

    def test_exact_retail_spans_and_fifteen_symbol_boundaries(self):
        for name, alias, vram, size in ROUTINES:
            off = (vram - 0x80010000) + ROM_BASE
            with self.subTest(routine=name):
                self.assertEqual(self.built[off : off + size], self.retail[off : off + size])

        link_map = BUILT_MAP.read_text()
        for obj, routines in (
            ("src/gte_vec_length", ROUTINES[:1]),
            ("src/gte_vec_length_q12", ROUTINES[1:2]),
            ("src/gte_rotate_vec16_to32", ROUTINES[2:3]),
            ("src/gte_rotate_vec16_to16", ROUTINES[3:4]),
            ("src/gte_dot_vec16", ROUTINES[4:5]),
            ("src/gte_dot_vec16_q12", ROUTINES[5:6]),
            ("src/gte_vec_length_sq", ROUTINES[6:7]),
            ("src/gte_cross_vec16_q12", ROUTINES[7:8]),
            ("src/gte_cross_vec16", ROUTINES[8:9]),
            ("src/gte_scale_vec16_to32", ROUTINES[9:10]),
            ("src/gte_scale_vec16_to32_q12", ROUTINES[10:11]),
            ("src/gte_scale_vec16_to16_q12", ROUTINES[11:12]),
            ("src/gte_add_scaled_vec16_to32", ROUTINES[12:13]),
            ("src/gte_add_scaled_vec16_to32_q12", ROUTINES[13:14]),
            ("src/gte_add_scaled_vec16_to16_q12", ROUTINES[14:15]),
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

    def _write_vec16(self, vm, addr, v):
        for i, c in enumerate(v):
            vm.w16(addr + 2 * i, c)

    def _write_vec32(self, vm, addr, v):
        for i, c in enumerate(v):
            vm.w32(addr + 4 * i, c)

    def _read_vec16(self, vm, addr):
        return tuple(_s16(vm.r16(addr + 2 * i)) for i in range(3))

    def _read_vec32(self, vm, addr):
        return tuple(_s32(vm.r32(addr + 4 * i)) for i in range(3))

    def _set_rot_matrix(self, vm, rows):
        # Pack 3x3 s16 rotation matrix into GTE control registers 0..4 (RT11..RT33)
        r = [[v & 0xFFFF for v in row] for row in rows]
        vm.gte_ctrl[0] = r[0][0] | (r[0][1] << 16)
        vm.gte_ctrl[1] = r[0][2] | (r[1][0] << 16)
        vm.gte_ctrl[2] = r[1][1] | (r[1][2] << 16)
        vm.gte_ctrl[3] = r[2][0] | (r[2][1] << 16)
        vm.gte_ctrl[4] = r[2][2]

    def test_length_rotation_dot_cross_scale_and_accumulate_behavior(self):
        a_addr = 0x80120000
        b_addr = 0x80120040
        out_addr = 0x80120080

        # 1. gteVecLength (sf=0 -> SquareRoot0) & func_80013D94 (sf=1 -> SquareRoot12)
        #    Both take const s32 vec[3] (low 16 bits -> IR1..IR3). Sony SquareRoot0/12
        #    use an 8-bit LUT: SquareRoot0(250000) == 499, SquareRoot12(6103) == 4990.
        for vram, vec32, exp in (
            (0x80013D64, (300, -400, 0), 499),
            (0x80013D94, (3000, -4000, 0), 4990),
        ):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                self._write_vec32(vm, a_addr, vec32)
            ret_b = vm_b.call(vram, a_addr)
            ret_r = vm_r.call(vram, a_addr)
            self.assertEqual(ret_b, ret_r)
            self.assertEqual(ret_b, exp)
            self.assertEqual(vm_b.gte[25:28], vm_r.gte[25:28])

        # 2. gteRotateVec16To32 (sf=12, 32-bit out) & func_80013DEC (sf=12, 16-bit out)
        #    Both rotate SVECTOR $a0 by current GTE RT matrix into $a1 and return $v0 = $a1
        rot = ((0, -4096, 0), (4096, 0, 0), (0, 0, 4096))  # +90 deg around Z
        vec = (1000, -250, 750)
        for vram, out_bits in ((0x80013DC4, 32), (0x80013DEC, 16)):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                self._set_rot_matrix(vm, rot)
                self._write_vec16(vm, a_addr, vec)
            ret_b = vm_b.call(vram, a_addr, out_addr)
            ret_r = vm_r.call(vram, a_addr, out_addr)
            self.assertEqual(_u32(ret_b), _u32(ret_r))
            self.assertEqual(_u32(ret_b), out_addr)
            out_b = self._read_vec32(vm_b, out_addr) if out_bits == 32 else self._read_vec16(vm_b, out_addr)
            out_r = self._read_vec32(vm_r, out_addr) if out_bits == 32 else self._read_vec16(vm_r, out_addr)
            self.assertEqual(out_b, out_r)
            self.assertEqual(out_b, (250, 1000, 750))

        # 3. gteDotVec16 (s16, s16), gteDotVec16Q12 (s16, s16), gteVecLengthSq (s32)
        for vram, va, vb, exp in (
            (0x80013E20, (100, -200, 300), (400, 500, -600), 100 * 400 - 200 * 500 - 300 * 600),
            (0x80013E5C, (4096, 2048, -1024), (2048, 4096, 4096), (4096 * 2048 + 2048 * 4096 - 1024 * 4096) >> 12),
            (0x80013E98, (300, -400, 1200), None, 300 * 300 + 400 * 400 + 1200 * 1200),
        ):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                if vb is not None:
                    self._write_vec16(vm, a_addr, va)
                    self._write_vec16(vm, b_addr, vb)
                    vm.w16(b_addr + 6, 0x9234)
                    vm.gte_ctrl[:5] = [0xffffffff] * 5
                else:
                    self._write_vec32(vm, a_addr, va)
            ret_b = vm_b.call(vram, a_addr, b_addr if vb is not None else 0)
            ret_r = vm_r.call(vram, a_addr, b_addr if vb is not None else 0)
            self.assertEqual(ret_b, ret_r)
            self.assertEqual(ret_b, exp)
            if vb is not None:
                self.assertEqual(vm_b.gte_ctrl, vm_r.gte_ctrl)
                self.assertEqual(vm_b.gte_ctrl[1:5], [0x92340000 | (vb[2] & 0xffff), 0, 0, 0])

        # 4. gteCrossVec16Q12 (sf=12, s16 out) & func_80013F20 (sf=0, s16 out)
        #    Signature: ($a0 = a, $a1 = b, $a2 = out); GTE `op` with D=a, IR=b computes (a x b) >> (12*sf)
        for vram, va, vb, exp in (
            (0x80013EC8, (4096, 0, 0), (0, 4096, 0), (0, 0, 4096)),
            (0x80013F20, (10, 20, 30), (-5, 7, 11), (20 * 11 - 30 * 7, 30 * -5 - 10 * 11, 10 * 7 - 20 * -5)),
        ):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                self._write_vec16(vm, a_addr, va)
                self._write_vec16(vm, b_addr, vb)
            vm_b.call(vram, a_addr, b_addr, out_addr)
            vm_r.call(vram, a_addr, b_addr, out_addr)
            out_b = self._read_vec16(vm_b, out_addr)
            out_r = self._read_vec16(vm_r, out_addr)
            self.assertEqual(out_b, out_r)
            self.assertEqual(out_b, exp)

        # 5. Scaling (`gpf`) & scale-and-accumulate (`gpl`):
        #    Signatures: ($a0 = out, $a1 = scale, $a2 = vec[, $a3 = base]); all return $v0 = $a0
        for vram, out_bits, base, vec, scale, exp_out in (
            (0x80013F78, 32, None, (100, -200, 300), 10, (1000, -2000, 3000)),
            (0x80013FB4, 32, None, (4096, -2048, 1024), 2048, (2048, -1024, 512)),
            (0x80013FF0, 16, None, (4096, -2048, 1024), 2048, (2048, -1024, 512)),
            (0x80014038, 32, (1000, -500, 250), (100, -200, 300), 10, (2000, -2500, 3250)),
            (0x80014080, 32, (1000, -500, 250), (4096, -2048, 1024), 2048, (3048, -1524, 762)),
            (0x800140C8, 16, (1000, -500, 250), (4096, -2048, 1024), 2048, (3048, -1524, 762)),
            # Signed 16-bit IR0 wrap: scale=40000 wraps to -25536 in GTE IR0
            (0x80013F78, 32, None, (10, -20, 30), 40000, (-255360, 510720, -766080)),
        ):
            vm_b, vm_r = FullGteVM(self.built), FullGteVM(self.retail)
            for vm in (vm_b, vm_r):
                self._write_vec16(vm, a_addr, vec)
                if base is not None:
                    if out_bits == 32:
                        self._write_vec32(vm, b_addr, base)
                    else:
                        self._write_vec16(vm, b_addr, base)
            ret_b = vm_b.call(vram, out_addr, scale, a_addr, b_addr if base is not None else 0)
            ret_r = vm_r.call(vram, out_addr, scale, a_addr, b_addr if base is not None else 0)
            self.assertEqual(_u32(ret_b), _u32(ret_r))
            self.assertEqual(_u32(ret_b), out_addr)
            out_b = self._read_vec32(vm_b, out_addr) if out_bits == 32 else self._read_vec16(vm_b, out_addr)
            out_r = self._read_vec32(vm_r, out_addr) if out_bits == 32 else self._read_vec16(vm_r, out_addr)
            self.assertEqual(out_b, out_r)
            self.assertEqual(out_b, exp_out)
            self.assertEqual(vm_b.gte[25:28], vm_r.gte[25:28])


if __name__ == "__main__":
    unittest.main()
