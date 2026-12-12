"""Regression tests for signed-16-bit GTE IR0 scale boundaries in retail TM3.

Executes the actual retail SCUS_942.49 MIPS-I + GTE instructions for:
  1. applyGroundContactImpulse (0x8004B2A4) + gteVecLength + gteNormalizeVec32To16
     + gteScaleVec16To32 + applyContactImpulse (0x80033E68)
  2. applyRingContactDamage (0x8004B0A0) shockwave distance > 2048 sign reversal
  3. player_camera_update follow step via gteAddScaledVec16To32Q12 (0x80014080)
  4. projectile_init velocity step via gteScaleVec16To32Q12 (0x80013FB4)
"""

import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ROM_PATH = ROOT / "SCUS_942.49"
LOAD_ADDR = 0x80010000
ROM_BASE = 0x800

# Verified retail addresses in SCUS_942.49
ADDR_APPLY_GROUND_CONTACT = 0x8004B2A4
ADDR_APPLY_RING_CONTACT = 0x8004B0A0
ADDR_APPLY_CONTACT_IMPULSE = 0x80033E68
ADDR_GTE_VEC_LENGTH = 0x80013D64
ADDR_GTE_SCALE_16_TO_32 = 0x80013F78
ADDR_GTE_SCALE_16_TO_32_Q12 = 0x80013FB4
ADDR_GTE_ADD_SCALED_16_TO_32_Q12 = 0x80014080
ADDR_GTE_NORM_32_TO_16 = 0x8001E430
ADDR_SQRT0 = 0x8005B21C
ADDR_INSERT_UNIQUE = 0x80028BA4
ADDR_TRIGGER_RUMBLE = 0x8004745C
ADDR_FUNC_80026030 = 0x80026030
ADDR_CONSIDER_TARGET = 0x8001A5E8
ADDR_CHEAT_TABLE = 0x8007EB88
ADDR_IMPULSE_THRESHOLDS = 0x8008A4B8
ADDR_VNORM_TABLE = 0x8007DD58

# Verified struct offsets (EntityHeader, GroundAreaEffect, MovingAreaEffect, VehicleVitals)
EH_SIZE = 48
EH_POS = 28
GAE_OWNER = 48
RING_OWNER = 224
RING_HIT_MODE = 248
RING_RADIAL = 148
RING_LIFT = 152
RING_AFFECTS_OWNER = 264
RING_DAMAGE = 156
VEH_CONTACTS = 1592
CP_SIZE = 112
CP_IMPULSE = 68
VEH_MODE = 3328
VEH_VIEWPORT = 3924
VEH_HEALTH = 4092
VEH_MAX_HEALTH = 4096

RUNTIME_IMPULSE_THRESHOLDS = (308, 770, 1848, 2464, 3080, 3696)


def _s8(x):
    x &= 0xFF
    return x - 0x100 if x & 0x80 else x


def _s16(x):
    x &= 0xFFFF
    return x - 0x10000 if x & 0x8000 else x


def _s32(x):
    x &= 0xFFFFFFFF
    return x - 0x100000000 if x & 0x80000000 else x


def _u32(x):
    return x & 0xFFFFFFFF


class MipsArithmeticOverflow(OverflowError):
    def __init__(self, pc):
        self.pc = pc
        super().__init__(f"MIPS integer overflow at {pc:#010x}")


def checked_signed_result(value, pc):
    if not -(1 << 31) <= value < (1 << 31):
        raise MipsArithmeticOverflow(pc)
    return _u32(value)


def _lzcs_count(val):
    val &= 0xFFFFFFFF
    sign = (val >> 31) & 1
    cnt = 0
    for bit in range(31, -1, -1):
        if ((val >> bit) & 1) == sign:
            cnt += 1
        else:
            break
    return cnt


class MipsGteVM:
    """Minimal MIPS-I + PSX GTE interpreter for retail SCUS_942.49 verification."""

    def __init__(self, image_bytes):
        self.mem = bytearray(0x200000)
        self.mem[0x10000:0x10000 + len(image_bytes) - ROM_BASE] = image_bytes[ROM_BASE:]
        self.regs = [0] * 32
        self.hi = 0
        self.lo = 0
        self.gte = [0] * 32
        self.hooks = {}

    def _off(self, addr):
        a = addr & 0x1FFFFFFF
        if a >= len(self.mem):
            raise MemoryError(f"OOB access {addr:#x}")
        return a

    def r8(self, a):
        return self.mem[self._off(a)]

    def r16(self, a):
        return struct.unpack_from("<H", self.mem, self._off(a))[0]

    def r32(self, a):
        return struct.unpack_from("<I", self.mem, self._off(a))[0]

    def w8(self, a, v):
        self.mem[self._off(a)] = v & 0xFF

    def w16(self, a, v):
        struct.pack_into("<H", self.mem, self._off(a), v & 0xFFFF)

    def w32(self, a, v):
        struct.pack_into("<I", self.mem, self._off(a), v & 0xFFFFFFFF)

    def _set_gte(self, rd, val):
        if rd in (8, 9, 10, 11):
            self.gte[rd] = _s16(val)
        elif rd == 30:
            self.gte[30] = _s32(val)
            self.gte[31] = _lzcs_count(val)
        else:
            self.gte[rd] = _s32(val)

    def exec_insn(self, insn, pc):
        op = (insn >> 26) & 0x3F
        rs = (insn >> 21) & 0x1F
        rt = (insn >> 16) & 0x1F
        rd = (insn >> 11) & 0x1F
        sh = (insn >> 6) & 0x1F
        fn = insn & 0x3F
        imm = insn & 0xFFFF
        simm = _s16(imm)
        tgt = (pc & 0xF0000000) | ((insn & 0x03FFFFFF) << 2)
        next_pc = None
        if insn == 0:
            pass
        elif op == 0:
            if fn == 0x00:
                self.regs[rd] = _u32(self.regs[rt] << sh)
            elif fn == 0x02:
                self.regs[rd] = _u32(self.regs[rt]) >> sh
            elif fn == 0x03:
                self.regs[rd] = _u32(_s32(self.regs[rt]) >> sh)
            elif fn == 0x04:
                self.regs[rd] = _u32(self.regs[rt] << (self.regs[rs] & 31))
            elif fn == 0x06:
                self.regs[rd] = _u32(self.regs[rt]) >> (self.regs[rs] & 31)
            elif fn == 0x07:
                self.regs[rd] = _u32(_s32(self.regs[rt]) >> (self.regs[rs] & 31))
            elif fn == 0x08:
                next_pc = self.regs[rs]
            elif fn == 0x09:
                self.regs[rd] = _u32(pc + 8)
                next_pc = self.regs[rs]
            elif fn == 0x10:
                self.regs[rd] = self.hi
            elif fn == 0x12:
                self.regs[rd] = self.lo
            elif fn == 0x18:
                p = _s32(self.regs[rs]) * _s32(self.regs[rt])
                self.lo, self.hi = _u32(p), _u32(p >> 32)
            elif fn == 0x19:
                p = _u32(self.regs[rs]) * _u32(self.regs[rt])
                self.lo, self.hi = _u32(p), _u32(p >> 32)
            elif fn == 0x1A:
                a, b = _s32(self.regs[rs]), _s32(self.regs[rt])
                q = int(a / b) if b != 0 else (-1 if a >= 0 else 1)
                self.lo, self.hi = _u32(q), _u32(a - q * b if b != 0 else a)
            elif fn == 0x1B:
                a, b = _u32(self.regs[rs]), _u32(self.regs[rt])
                self.lo = _u32(a // b) if b else 0xFFFFFFFF
                self.hi = _u32(a % b) if b else a
            elif fn == 0x20:
                self.regs[rd] = checked_signed_result(_s32(self.regs[rs]) + _s32(self.regs[rt]), pc)
            elif fn == 0x21:
                self.regs[rd] = _u32(self.regs[rs] + self.regs[rt])
            elif fn == 0x22:
                self.regs[rd] = checked_signed_result(_s32(self.regs[rs]) - _s32(self.regs[rt]), pc)
            elif fn == 0x23:
                self.regs[rd] = _u32(self.regs[rs] - self.regs[rt])
            elif fn == 0x24:
                self.regs[rd] = self.regs[rs] & self.regs[rt]
            elif fn == 0x25:
                self.regs[rd] = self.regs[rs] | self.regs[rt]
            elif fn == 0x26:
                self.regs[rd] = self.regs[rs] ^ self.regs[rt]
            elif fn == 0x27:
                self.regs[rd] = _u32(~(self.regs[rs] | self.regs[rt]))
            elif fn == 0x2A:
                self.regs[rd] = 1 if _s32(self.regs[rs]) < _s32(self.regs[rt]) else 0
            elif fn == 0x2B:
                self.regs[rd] = 1 if _u32(self.regs[rs]) < _u32(self.regs[rt]) else 0
            elif fn == 0x0D:
                pass
            else:
                raise ValueError(f"Unsupported R-type {insn:#x} at {pc:#x}")
        elif op == 0x01:
            v = _s32(self.regs[rs])
            if rt == 0x00 and v < 0:
                next_pc = _u32(pc + 4 + (simm << 2))
            elif rt == 0x01 and v >= 0:
                next_pc = _u32(pc + 4 + (simm << 2))
        elif op == 0x02:
            next_pc = tgt
        elif op == 0x03:
            self.regs[31] = _u32(pc + 8)
            next_pc = tgt
        elif op == 0x04:
            if self.regs[rs] == self.regs[rt]:
                next_pc = _u32(pc + 4 + (simm << 2))
        elif op == 0x05:
            if self.regs[rs] != self.regs[rt]:
                next_pc = _u32(pc + 4 + (simm << 2))
        elif op == 0x06:
            if _s32(self.regs[rs]) <= 0:
                next_pc = _u32(pc + 4 + (simm << 2))
        elif op == 0x07:
            if _s32(self.regs[rs]) > 0:
                next_pc = _u32(pc + 4 + (simm << 2))
        elif op == 0x08:
            self.regs[rt] = checked_signed_result(_s32(self.regs[rs]) + simm, pc)
        elif op == 0x09:
            self.regs[rt] = _u32(self.regs[rs] + simm)
        elif op == 0x0A:
            self.regs[rt] = 1 if _s32(self.regs[rs]) < simm else 0
        elif op == 0x0B:
            self.regs[rt] = 1 if _u32(self.regs[rs]) < _u32(simm) else 0
        elif op == 0x0C:
            self.regs[rt] = self.regs[rs] & imm
        elif op == 0x0D:
            self.regs[rt] = self.regs[rs] | imm
        elif op == 0x0E:
            self.regs[rt] = self.regs[rs] ^ imm
        elif op == 0x0F:
            self.regs[rt] = _u32(imm << 16)
        elif op == 0x20:
            self.regs[rt] = _u32(_s8(self.r8(self.regs[rs] + simm)))
        elif op == 0x21:
            self.regs[rt] = _u32(_s16(self.r16(self.regs[rs] + simm)))
        elif op == 0x23:
            self.regs[rt] = self.r32(self.regs[rs] + simm)
        elif op == 0x24:
            self.regs[rt] = self.r8(self.regs[rs] + simm)
        elif op == 0x25:
            self.regs[rt] = self.r16(self.regs[rs] + simm)
        elif op in (0x22, 0x26, 0x2A, 0x2E):  # lwl, lwr, swl, swr (little endian)
            address = self.regs[rs] + simm
            lane = address & 3
            if op in (0x22, 0x2A):
                first, register_byte, count = address - lane, 3 - lane, lane + 1
            else:
                first, register_byte, count = address, 0, 4 - lane
            for i in range(count):
                shift = 8 * (register_byte + i)
                if op in (0x22, 0x26):
                    self.regs[rt] = (self.regs[rt] & ~(255 << shift)) | (self.r8(first + i) << shift)
                else:
                    self.w8(first + i, self.regs[rt] >> shift)
        elif op == 0x28:
            self.w8(self.regs[rs] + simm, self.regs[rt])
        elif op == 0x29:
            self.w16(self.regs[rs] + simm, self.regs[rt])
        elif op == 0x2B:
            self.w32(self.regs[rs] + simm, self.regs[rt])
        elif op == 0x32:
            self._set_gte(rt, self.r32(self.regs[rs] + simm))
        elif op == 0x3A:
            self.w32(self.regs[rs] + simm, self.gte[rt])
        elif op == 0x12:
            if rs == 0:
                self.regs[rt] = _u32(self.gte[rd])
            elif rs == 4:
                self._set_gte(rd, self.regs[rt])
            elif (insn & 0x3F) == 0x28:  # sqr
                sf = 12 if ((insn >> 19) & 1) else 0
                for i in range(3):
                    v = self.gte[9 + i]
                    m = (v * v) >> sf
                    self.gte[25 + i] = _s32(m)
                    self.gte[9 + i] = max(0, min(32767, m))
            elif (insn & 0x3F) == 0x3D:  # gpf
                sf = 12 if ((insn >> 19) & 1) else 0
                ir0 = self.gte[8]
                for i in range(3):
                    m = (ir0 * self.gte[9 + i]) >> sf
                    self.gte[25 + i] = _s32(m)
                    self.gte[9 + i] = max(-32768, min(32767, m))
            elif (insn & 0x3F) == 0x3E:  # gpl
                sf = 12 if ((insn >> 19) & 1) else 0
                ir0 = self.gte[8]
                for i in range(3):
                    acc = (self.gte[25 + i] << sf) + ir0 * self.gte[9 + i]
                    m = acc >> sf
                    self.gte[25 + i] = _s32(m)
                    self.gte[9 + i] = max(-32768, min(32767, m))
            else:
                raise ValueError(f"Unsupported COP2 {insn:#x} at {pc:#x}")
        else:
            raise ValueError(f"Unsupported op {op:#x} ({insn:#x}) at {pc:#x}")
        self.regs[0] = 0
        return next_pc

    def call(self, entry, a0=0, a1=0, a2=0, a3=0):
        self.regs[4], self.regs[5] = _u32(a0), _u32(a1)
        self.regs[6], self.regs[7] = _u32(a2), _u32(a3)
        self.regs[28] = 0x800894C0
        self.regs[29] = 0x801F0000
        self.regs[31] = 0x80000000
        pc = entry
        for _ in range(50000):
            if pc == 0x80000000:
                return _s32(self.regs[2])
            if pc in self.hooks:
                pc = self.hooks[pc](self)
                continue
            insn = self.r32(pc)
            nxt = self.exec_insn(insn, pc)
            if nxt is not None:
                self.exec_insn(self.r32(pc + 4), pc + 4)
                pc = nxt
            else:
                pc = _u32(pc + 4)
        raise RuntimeError(f"Execution limit exceeded at {pc:#x}")


class MipsSignedArithmeticTests(unittest.TestCase):
    def test_overflow_preserves_destination_and_unsigned_variant_wraps(self):
        vm = MipsGteVM(bytes(ROM_BASE))
        for signed, unsigned, lhs, rhs, wrapped in (
            (0x00851020, 0x00851021, 0x7fffffff, 1, 0x80000000),  # add/addu v0,a0,a1
            (0x00851022, 0x00851023, 0x80000000, 1, 0x7fffffff),  # sub/subu v0,a0,a1
            (0x2082ffff, 0x2482ffff, 0x80000000, 0, 0x7fffffff),  # addi/addiu v0,a0,-1
        ):
            with self.subTest(instruction=hex(signed)):
                vm.regs[2], vm.regs[4], vm.regs[5] = 99, lhs, rhs
                with self.assertRaises(MipsArithmeticOverflow):
                    vm.exec_insn(signed, 0x80010000)
                self.assertEqual(vm.regs[2], 99)
                vm.exec_insn(unsigned, 0x80010000)
                self.assertEqual(vm.regs[2], wrapped)


@unittest.skipUnless(ROM_PATH.exists(), "SCUS_942.49 retail image not present")
class GteSignedScaleBoundaryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rom = ROM_PATH.read_bytes()

    def _run_ground_contact(self, eff_pos, tgt_pos, opt12, opt15, tgt_mode, own_mode):
        vm = MipsGteVM(self.rom)
        vm.w32(ADDR_CHEAT_TABLE + 12 * 8 + 4, 1 if opt12 else 0)
        vm.w32(ADDR_CHEAT_TABLE + 15 * 8 + 4, 1 if opt15 else 0)
        for i, threshold in enumerate(RUNTIME_IMPULSE_THRESHOLDS):
            vm.w32(ADDR_IMPULSE_THRESHOLDS + 4 * i, threshold)
        own_ent = 0x80110000 + EH_SIZE
        tgt_ent = 0x80120000 + EH_SIZE
        eff_ent = 0x80130000 + EH_SIZE
        for i in range(3):
            vm.w16(eff_ent - EH_SIZE + EH_POS + 2 * i, eff_pos[i])
            vm.w16(tgt_ent - EH_SIZE + EH_POS + 2 * i, tgt_pos[i])
        vm.w32(eff_ent + GAE_OWNER, own_ent)
        vm.w8(own_ent + VEH_MODE, own_mode)
        vm.w8(tgt_ent + VEH_MODE, tgt_mode)
        vm.w32(tgt_ent + VEH_VIEWPORT, 0)
        rumbles = []
        vm.hooks[ADDR_INSERT_UNIQUE] = lambda m: (m.regs.__setitem__(2, 1), m.regs[31])[1]
        vm.hooks[ADDR_TRIGGER_RUMBLE] = lambda m: (
            rumbles.append((_s32(m.regs[4]), _s32(m.regs[5]))),
            m.regs[31],
        )[1]
        ret = vm.call(ADDR_APPLY_GROUND_CONTACT, tgt_ent, eff_ent)
        cps = [
            tuple(_s32(vm.r32(tgt_ent + VEH_CONTACTS + i * CP_SIZE + CP_IMPULSE + 4 * j)) for j in range(3))
            for i in range(8)
        ]
        self.assertTrue(all(cp == cps[0] for cp in cps))
        return ret, cps[0], rumbles[0] if rumbles else None

    def test_ground_contact_zero_vector_cancels_ir0_wrap(self):
        ret, imp, rumble = self._run_ground_contact((100, 0, 200), (100, 0, 200), True, False, 1, 2)
        self.assertEqual(ret, 1)
        self.assertEqual(imp, (0, 0, 0))
        self.assertEqual(rumble, (0, 1))

    def test_ground_contact_min_nonzero_reverses_primary_under_option12(self):
        # Option 12 OFF pulls inward (+X)
        _, imp_off, _ = self._run_ground_contact((101, 0, 200), (100, 0, 200), False, False, 1, 2)
        self.assertEqual(imp_off, (33554432, 0, 8388608))
        # Option 12 ON hits strength = 0x8000 -> IR0 = -32768 (repels -X), lateral stays +Z
        _, imp_on, rumble = self._run_ground_contact((101, 0, 200), (100, 0, 200), True, False, 1, 2)
        self.assertEqual(imp_on, (-134217728, 0, 33554432))
        self.assertEqual(rumble, (0, 1))
        # Diagonal (1,1,1) still has SquareRoot0(3) == 1 -> reverses all primary components
        _, imp_diag, _ = self._run_ground_contact((101, 1, 201), (100, 0, 200), True, False, 1, 2)
        self.assertEqual(imp_diag, (-96829440, -58097664, -58097664))
        # One unit farther (2,0,0) -> strength = 0x4200 <= 0x7FFF -> pulls inward (+X)
        _, imp_d2, _ = self._run_ground_contact((102, 0, 200), (100, 0, 200), True, False, 1, 2)
        self.assertEqual(imp_d2, (69206016, 0, 17301504))

    def test_ground_contact_owner_mode_reduction_prevents_cpu_to_cpu_reversal(self):
        # CPU owner (mode 2) hitting CPU target (mode 2): strength 0x8000 -> 0x6000 (pulls inward)
        _, imp_c2c, rumble_c2c = self._run_ground_contact((101, 0, 200), (100, 0, 200), True, False, 2, 2)
        self.assertEqual(imp_c2c, (100663296, 0, 25165824))
        self.assertIsNone(rumble_c2c)
        # Human owner (mode 1) hitting CPU target (mode 2): no reduction -> still reverses (-X)
        _, imp_p2c, rumble_p2c = self._run_ground_contact((101, 0, 200), (100, 0, 200), True, False, 2, 1)
        self.assertEqual(imp_p2c, (-134217728, 0, 33554432))
        self.assertIsNone(rumble_p2c)
        # Option 12 + Option 15 doubles impulse (-268435456, 0, 67108864)
        _, imp_12_15, rumble_12_15 = self._run_ground_contact((101, 0, 200), (100, 0, 200), True, True, 1, 2)
        self.assertEqual(imp_12_15, (-268435456, 0, 67108864))
        self.assertEqual(rumble_12_15, (0, 1))

    def test_ring_contact_damage_beyond_2048_reverses_impulse_and_heals(self):
        for dist_x, exp_imp, exp_hp in (
            (1024, (4194304, -4194304, 0), 4488),
            (2048, (0, 0, 0), 5000),
            (2560, (-2096640, 2097152, 0), 5256),
            (3072, (-4193280, 4194304, 0), 5512),
        ):
            vm = MipsGteVM(self.rom)
            tgt = 0x80120000 + EH_SIZE
            ring = 0x80130000 + EH_SIZE
            vm.w16(tgt - EH_SIZE + EH_POS, dist_x)
            vm.w16(ring - EH_SIZE + EH_POS, 0)
            vm.w32(ring + RING_OWNER, 0x80110000 + EH_SIZE)
            vm.w32(ring + RING_HIT_MODE, 0)
            vm.w32(ring + RING_RADIAL, 0x800)
            vm.w32(ring + RING_LIFT, 0x800)
            vm.w32(ring + RING_AFFECTS_OWNER, 1)
            vm.w32(ring + RING_DAMAGE, 1024)
            vm.w8(tgt + VEH_MODE, 2)
            vm.w32(tgt + VEH_HEALTH, 5000)
            vm.w32(tgt + VEH_MAX_HEALTH, 10000)
            vm.hooks[ADDR_INSERT_UNIQUE] = lambda m: (m.regs.__setitem__(2, 1), m.regs[31])[1]
            vm.hooks[ADDR_FUNC_80026030] = lambda m: m.regs[31]
            vm.hooks[ADDR_CONSIDER_TARGET] = lambda m: m.regs[31]
            vm.call(ADDR_APPLY_RING_CONTACT, tgt, ring)
            imp = tuple(_s32(vm.r32(tgt + VEH_CONTACTS + CP_IMPULSE + 4 * i)) for i in range(3))
            hp = _s32(vm.r32(tgt + VEH_HEALTH))
            self.assertEqual(imp, exp_imp)
            self.assertEqual(hp, exp_hp)

    def test_camera_follow_and_projectile_speed_ir0_wrap(self):
        # Constructed helper inputs: the in-car mode bypasses the 340-unit table slot.
        vm = MipsGteVM(self.rom)
        delta_a, horiz_a, cam_a = 0x80140000, 0x80140020, 0x80140040
        for i, v in enumerate((25000, 0, 25000)):
            vm.w32(delta_a + 4 * i, v)
            vm.w32(cam_a + 4 * i, 0)
        sqlen = vm.call(ADDR_GTE_NORM_32_TO_16, delta_a, horiz_a)
        dist = vm.call(ADDR_SQRT0, sqlen)
        self.assertEqual(dist, 35232)
        vm.call(ADDR_GTE_ADD_SCALED_16_TO_32_Q12, cam_a, dist - 340, horiz_a, cam_a)
        new_cam = tuple(_s32(vm.r32(cam_a + 4 * i)) for i in range(3))
        self.assertEqual(new_cam, (-21742, 0, -21742))

        # Projectile speed (projectile_init.c:203): 0x7FFF stays +32767, 0x8000 wraps to -32768
        out_a, dir_a = 0x80140060, 0x80140080
        for i, v in enumerate((4096, 0, 0)):
            vm.w16(dir_a + 2 * i, v)
        vm.call(ADDR_GTE_SCALE_16_TO_32_Q12, out_a, 32767, dir_a)
        self.assertEqual(_s32(vm.r32(out_a)), 32767)
        vm.call(ADDR_GTE_SCALE_16_TO_32_Q12, out_a, 32768, dir_a)
        self.assertEqual(_s32(vm.r32(out_a)), -32768)


if __name__ == "__main__":
    unittest.main()
