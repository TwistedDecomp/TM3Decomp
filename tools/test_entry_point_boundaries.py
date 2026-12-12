"""Retail entry-point boundary tests for vortex, projectile, and camera signed-scale paths.

Entry points executed (unmodified retail SCUS_942.49 MIPS-I + GTE instructions):
  1. Vortex:
     - func_8004A078 (0x8004A078): retail heap init
     - func_80032D3C (0x80032D3C): Club Kid special -> spawnEntity(0xF, ...)
       -> func_8002FB14 (GroundAreaEffect init) -> spawnCollisionCorners
     - func_8004AB6C (0x8004AB6C): retail frame loop (checkEntityGridCollisions ->
       func_8004A698 -> func_8004AAA8 -> updateGroundAreaEffect / func_8004AA0C)
       with real checkEntityPairCollision, dispatchEntityCollision,
       applyGroundContactImpulse (0x8004B2A4), insertUniqueEntity, applyContactImpulse
     - advanceContactPoint (0x800210F8): next physics tick velocity & position step
       using shipped CARS/*.CAR contact masses (wheel=256 -> accelScale=0x22220,
       body=128 -> accelScale=0x44440)
  2. Projectile:
     - initializeWeaponTables (0x8002C450): populates shipped D_8008AA78[] speeds
     - initProjectile (0x8002D740): full retail projectile init including
       orthonormalizeRotationColumns, dotVec32By16, gteScaleVec16To32Q12
  3. Camera:
     - updatePlayerCamera (0x8003F344): full retail chase camera update including
       gteNormalizeVec32To16 (VectorNormalS), SquareRoot0, gteAddScaledVec16To32Q12,
       setRotationMatrixY, ApplyMatrixLV, gteCrossVec16Q12, gteDotVec16

Callees hooked (non-math audio/terrain-query/visual side effects only):
  - Vortex: 0x800388D8 (kind-22 sound init -> 0), 0x8004745C (triggerRumble -> no-op),
    0x80013420 (terrain ground height -> 0 for ramp/curb height-matched cases)
  - Projectile: 0x80027080 (bullet flight init -> records speed arg, returns 1),
    0x8004A38C (sound spawnEntity(22, ...) -> 0)
  - Camera: 0x80013420 (terrain ground height -> 0),
    0x80013484 (traceMapSegment -> 0, unobstructed view)

Comparison basis:
  - Executes unmodified retail SCUS_942.49 code (including COP2 mvmva/op/sqr/gpf/gpl)
    and verifies observed dispatch pairs, impulses, next-tick velocities/positions,
    projectile direction vectors, and camera positions against exact expected values.
"""

import unittest

from test_gte_scale_boundaries import (
    ADDR_APPLY_GROUND_CONTACT,
    ADDR_CHEAT_TABLE,
    ADDR_IMPULSE_THRESHOLDS,
    CP_IMPULSE,
    CP_SIZE,
    EH_POS,
    EH_SIZE,
    ROM_PATH,
    RUNTIME_IMPULSE_THRESHOLDS,
    VEH_CONTACTS,
    VEH_MODE,
    VEH_VIEWPORT,
    _s16,
    _s32,
    _u32,
)
from test_shockwave_lifecycle import (
    ADDR_ACTIVE_COLLISION_CELLS,
    ADDR_ACTIVE_ENTITY_LIST,
    ADDR_ALLOC_HEAP,
    ADDR_ATTACHED_ENTITY_LIST,
    ADDR_HEAP_INIT,
    ADDR_LIST_INSERT,
    ADDR_SOUND_INIT,
    ADDR_TICK,
    ADDR_TRIGGER_RUMBLE,
    EH_COLLISION_RADIUS,
    EH_HAS_COLLISION,
    EH_KIND,
    RADIUS_CLUB_KID,
    ScratchpadRetailVM,
    build_linked_tilemap,
)

# Verified retail entry points in SCUS_942.49
ADDR_CLUBKID_VORTEX = 0x80032D3C
ADDR_DISPATCH_COLLISION = 0x8004A7A4
ADDR_ADVANCE_CONTACT = 0x800210F8
ADDR_INIT_WEAPON_TABLES = 0x8002C450
ADDR_INIT_PROJECTILE = 0x8002D740
ADDR_UPDATE_PLAYER_CAMERA = 0x8003F344
ADDR_GTE_ADD_SCALED_Q12 = 0x80014080

# Non-math hooks
ADDR_TERRAIN_HEIGHT = 0x80013420
ADDR_TRACE_MAP_SEGMENT = 0x80013484
ADDR_BULLET_FLIGHT_INIT = 0x80027080
ADDR_SPAWN_ENTITY = 0x8004A38C

# Shipped accelerationScale values from setupVehicleContacts (src/vehicle_contact_setup.c:220-223)
# All 16 CARS/*.CAR files use wheelContactMass=256 and bodyContactMass=128.
WHEEL_ACCEL_SCALE = 0x22220
BODY_ACCEL_SCALE = 0x44440


class FullGteRetailVM(ScratchpadRetailVM):
    """ScratchpadRetailVM extended with COP2 cfc2/ctc2/mvmva/op for matrix math."""

    def __init__(self, image_bytes):
        super().__init__(image_bytes)
        self.gte_ctrl = [0] * 32

    def _gte_mat(self, base):
        r = [self.gte_ctrl[base + i] & 0xFFFFFFFF for i in range(5)]
        return (
            (_s16(r[0] & 0xFFFF), _s16(r[0] >> 16), _s16(r[1] & 0xFFFF)),
            (_s16(r[1] >> 16), _s16(r[2] & 0xFFFF), _s16(r[2] >> 16)),
            (_s16(r[3] & 0xFFFF), _s16(r[3] >> 16), _s16(r[4] & 0xFFFF)),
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
                self.gte_ctrl[rd] = _s32(self.regs[rt])
                self.regs[0] = 0
                return None
            if (insn & 0x3F) == 0x12:  # mvmva
                sf = 12 if ((insn >> 19) & 1) else 0
                mx, vx, tx = (insn >> 17) & 3, (insn >> 15) & 3, (insn >> 13) & 3
                lm = (insn >> 10) & 1
                mat = self._gte_mat(mx * 8) if mx < 3 else ((0, 0, 0), (0, 0, 0), (0, 0, 0))
                if vx == 0:
                    vec = (_s16(self.gte[0] & 0xFFFF), _s16(self.gte[0] >> 16), _s16(self.gte[1] & 0xFFFF))
                elif vx == 1:
                    vec = (_s16(self.gte[2] & 0xFFFF), _s16(self.gte[2] >> 16), _s16(self.gte[3] & 0xFFFF))
                elif vx == 2:
                    vec = (_s16(self.gte[4] & 0xFFFF), _s16(self.gte[4] >> 16), _s16(self.gte[5] & 0xFFFF))
                else:
                    vec = (self.gte[9], self.gte[10], self.gte[11])
                tr = (
                    (self.gte_ctrl[tx * 8 + 5], self.gte_ctrl[tx * 8 + 6], self.gte_ctrl[tx * 8 + 7])
                    if tx < 3
                    else (0, 0, 0)
                )
                lo_lim = 0 if lm else -32768
                for i in range(3):
                    acc = (tr[i] << 12) + mat[i][0] * vec[0] + mat[i][1] * vec[1] + mat[i][2] * vec[2]
                    m = acc >> sf
                    self.gte[25 + i] = _s32(m)
                    self.gte[9 + i] = max(lo_lim, min(32767, m))
                self.regs[0] = 0
                return None
            if (insn & 0x3F) == 0x0C:  # op (outer product)
                sf = 12 if ((insn >> 19) & 1) else 0
                lo_lim = 0 if ((insn >> 10) & 1) else -32768
                d1 = _s16(self.gte_ctrl[0] & 0xFFFF)
                d2 = _s16(self.gte_ctrl[2] & 0xFFFF)
                d3 = _s16(self.gte_ctrl[4] & 0xFFFF)
                ir1, ir2, ir3 = self.gte[9], self.gte[10], self.gte[11]
                vals = (
                    (ir3 * d2 - ir2 * d3) >> sf,
                    (ir1 * d3 - ir3 * d1) >> sf,
                    (ir2 * d1 - ir1 * d2) >> sf,
                )
                for i in range(3):
                    self.gte[25 + i] = _s32(vals[i])
                    self.gte[9 + i] = max(lo_lim, min(32767, vals[i]))
                self.regs[0] = 0
                return None
        return super().exec_insn(insn, pc)


@unittest.skipUnless(ROM_PATH.exists(), "SCUS_942.49 retail image not present")
class EntryPointBoundaryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rom = ROM_PATH.read_bytes()

    def _run_vortex_tick(self, tgt_pos, opt12, tgt_mode, own_mode):
        vm = FullGteRetailVM(self.rom)
        vm.call(ADDR_HEAP_INIT, 0x80150000, 0x40000)
        build_linked_tilemap(vm, 0x80110000)
        vm.w32(ADDR_CHEAT_TABLE + 12 * 8 + 4, 1 if opt12 else 0)
        for i, th in enumerate(RUNTIME_IMPULSE_THRESHOLDS):
            vm.w32(ADDR_IMPULSE_THRESHOLDS + 4 * i, th)
        vm.w32(ADDR_ACTIVE_ENTITY_LIST, 0)
        vm.w32(ADDR_ATTACHED_ENTITY_LIST, 0)
        vm.w32(ADDR_ACTIVE_COLLISION_CELLS, 0)

        # Club Kid owner drops vortex at pivot (0, 0, 0) and is positioned away at (4000, 0, 0)
        own_hdr = vm.call(ADDR_ALLOC_HEAP, EH_SIZE + 0x1134)
        own_ent = own_hdr + EH_SIZE
        vm.w32(own_hdr + EH_KIND, 0)
        vm.w32(own_hdr + EH_COLLISION_RADIUS, RADIUS_CLUB_KID)
        vm.w32(own_hdr + EH_HAS_COLLISION, 1)
        vm.w8(own_ent + VEH_MODE, own_mode)
        for i in range(3):
            vm.w32(own_ent + 0x62C + 4 * i, 0)
        for i, v in enumerate((4000, 0, 0)):
            vm.w16(own_hdr + EH_POS + 2 * i, v)
        vm.call(ADDR_LIST_INSERT, own_hdr, ADDR_ACTIVE_ENTITY_LIST)

        # Distinct target vehicle at tgt_pos (so effect - target = -tgt_pos)
        tgt_hdr = vm.call(ADDR_ALLOC_HEAP, EH_SIZE + 0x1134)
        tgt_ent = tgt_hdr + EH_SIZE
        vm.w32(tgt_hdr + EH_KIND, 0)
        vm.w32(tgt_hdr + EH_COLLISION_RADIUS, RADIUS_CLUB_KID)
        vm.w32(tgt_hdr + EH_HAS_COLLISION, 1)
        vm.w8(tgt_ent + VEH_MODE, tgt_mode)
        vm.w32(tgt_ent + VEH_VIEWPORT, 0)
        for i in range(3):
            vm.w16(tgt_hdr + EH_POS + 2 * i, tgt_pos[i])
        vm.call(ADDR_LIST_INSERT, tgt_hdr, ADDR_ACTIVE_ENTITY_LIST)

        vm.hooks[ADDR_TERRAIN_HEIGHT] = lambda m: (m.regs.__setitem__(2, 0), m.regs[31])[1]
        vm.hooks[ADDR_SOUND_INIT] = lambda m: (m.regs.__setitem__(2, 0), m.regs[31])[1]
        vm.hooks[ADDR_TRIGGER_RUMBLE] = lambda m: m.regs[31]

        dispatches = []
        ground_calls = []
        vm.observers[ADDR_DISPATCH_COLLISION] = lambda m: dispatches.append(
            (m.r32(m.regs[4]), m.r32(m.regs[5]))
        )
        vm.observers[ADDR_APPLY_GROUND_CONTACT] = lambda m: ground_calls.append(
            (_u32(m.regs[4]), _u32(m.regs[5]))
        )

        # Spawn vortex via retail func_80032D3C(owner)
        vm.call(ADDR_CLUBKID_VORTEX, own_ent)
        vm.call(ADDR_TICK)  # frame 1: register vortex, corners, vehicles in grid
        dispatches.clear()
        ground_calls.clear()
        vm.call(ADDR_TICK)  # frame 2: checkEntityGridCollisions dispatches

        imp = tuple(_s32(vm.r32(tgt_ent + VEH_CONTACTS + CP_IMPULSE + 4 * j)) for j in range(3))

        # Next physics tick: updateVehicleDrive copies impulse -> acceleration,
        # then retail advanceContactPoint (0x800210F8) integrates velocity & position.
        physics = {}
        for name, idx, ascale in (("wheel", 0, WHEEL_ACCEL_SCALE), ("body", 4, BODY_ACCEL_SCALE)):
            cp = tgt_ent + VEH_CONTACTS + idx * CP_SIZE
            vm.w32(cp + 0x68, ascale)
            for j in range(3):
                vm.w32(cp + 0x2C + 4 * j, vm.r32(cp + CP_IMPULSE + 4 * j))
                vm.w32(cp + 0x14 + 4 * j, 0)
                vm.w32(cp + 0x20 + 4 * j, 0)
            vm.call(ADDR_ADVANCE_CONTACT, cp)
            vel = tuple(_s32(vm.r32(cp + 0x20 + 4 * j)) for j in range(3))
            dpos = tuple(_s16(vm.r16(cp + 0x0C + 2 * j)) for j in range(3))
            physics[name] = (vel, dpos)

        return {
            "pairs": dispatches,
            "ground_calls": len(ground_calls),
            "impulse": imp,
            "wheel": physics["wheel"],
            "body": physics["body"],
        }

    def test_vortex_grid_dispatch_and_next_tick_physics(self):
        # 1. Target at (-1, 0, 0) in cell (31,32): direct (0, 15) pair dispatches FIRST,
        # corners follow (gcalls=3), deduplicated by insertUniqueEntity -> 1 impulse applied.
        off = self._run_vortex_tick((-1, 0, 0), opt12=False, tgt_mode=1, own_mode=1)
        self.assertEqual(off["pairs"][0], (0, 15))
        self.assertEqual(off["ground_calls"], 3)
        self.assertEqual(off["impulse"], (33554432, 0, 8388608))
        self.assertEqual(off["wheel"], ((17895424, 0, 4473856), (146, 0, 36)))
        self.assertEqual(off["body"], ((35790848, 0, 8947712), (291, 0, 73)))

        # 2. Target at (+1, 0, 0) in same cell (32,32) as vortex: corner (16, 0) dispatches FIRST!
        same_cell = self._run_vortex_tick((1, 0, 0), opt12=False, tgt_mode=1, own_mode=1)
        self.assertEqual(same_cell["pairs"][0], (16, 0))
        self.assertEqual(same_cell["impulse"], (-33554432, 0, -8388608))

        # 3. opt12=ON, Human->Human at (-1, 0, 0): strength=0x8000 -> IR0=-32768 REVERSES impulse!
        # Next tick blasts vehicle AWAY from vortex by -583 (wheel) / -1165 (body) world units!
        on_hh = self._run_vortex_tick((-1, 0, 0), opt12=True, tgt_mode=1, own_mode=1)
        self.assertEqual(on_hh["impulse"], (-134217728, 0, 33554432))
        self.assertEqual(on_hh["wheel"], ((-71581696, 0, 17895424), (-583, 0, 146)))
        self.assertEqual(on_hh["body"], ((-143163392, 0, 35790848), (-1165, 0, 291)))

        # 4. opt12=ON, CPU->CPU at (-1, 0, 0): 3/4 reduction (0x6000) stays positive, pulls INWARD!
        on_cc = self._run_vortex_tick((-1, 0, 0), opt12=True, tgt_mode=2, own_mode=2)
        self.assertEqual(on_cc["impulse"], (100663296, 0, 25165824))
        self.assertEqual(on_cc["wheel"], ((53686272, 0, 13421568), (437, 0, 109)))
        self.assertEqual(on_cc["body"], ((107372544, 0, 26843136), (874, 0, 218)))

        # 5. Exact overlap (0, 0, 0): zero direction -> zero impulse; distance=2: strength=0x4200, no wrap
        zero = self._run_vortex_tick((0, 0, 0), opt12=True, tgt_mode=1, own_mode=1)
        self.assertEqual(zero["impulse"], (0, 0, 0))
        d2 = self._run_vortex_tick((-2, 0, 0), opt12=True, tgt_mode=1, own_mode=1)
        self.assertEqual(d2["impulse"], (69206016, 0, 17301504))
        self.assertEqual(d2["body"], ((73818624, 0, 18454656), (601, 0, 150)))

        # 6. Flat floor offset (Club Kid size.y/2 = 55): distance=55 -> no wrap (dpos.x=+1)
        flat = self._run_vortex_tick((-1, -55, 0), opt12=True, tgt_mode=1, own_mode=1)
        self.assertEqual(flat["wheel"][1], (1, 36, 0))

    def _run_init_projectile(self, kind, opt10, body_vel_x_q12):
        vm = FullGteRetailVM(self.rom)
        vm.call(ADDR_INIT_WEAPON_TABLES)
        vm.w32(ADDR_CHEAT_TABLE + 10 * 8 + 4, 1 if opt10 else 0)
        flight_speeds = []
        vm.hooks[ADDR_BULLET_FLIGHT_INIT] = lambda m: (
            flight_speeds.append(_s32(m.r32(m.regs[29] + 16))),
            m.regs.__setitem__(2, 1),
            m.regs[31],
        )[2]
        vm.hooks[ADDR_SPAWN_ENTITY] = lambda m: (m.regs.__setitem__(2, 0), m.regs[31])[1]

        eff = 0x80120000 + EH_SIZE
        own = 0x80130000 + EH_SIZE
        origin = 0x80140000
        aim = 0x80140100
        args = 0x80140200
        for i, v in enumerate((0, 0, 4096, 0, 4096, 0, -4096, 0, 0)):
            vm.w16(aim + 2 * i, v)
        for idx in (6, 7):
            vm.w32(own + VEH_CONTACTS + idx * CP_SIZE + 0x20, body_vel_x_q12)
        for i, v in enumerate((0, kind, own, 0, origin, aim, 1)):
            vm.w32(args + 4 * i, v)
        vm.call(ADDR_INIT_PROJECTILE, eff, args)
        return (
            vm.r16(eff + 0x70),
            tuple(_s16(vm.r16(eff + 0x10 + 2 * i)) for i in range(3)),
            flight_speeds[0],
        )

    def test_init_projectile_driving_vs_vortex_knockback_boundary(self):
        # Fastest shipped car (Primeval turbo 7566 u/s) + fastest projectile (kind=6, 10000 u/s)
        # + opt10 (2x = 20000 u/s): speed=27566 < 32768 -> NO wrap under normal driving!
        spd, d, fspd = self._run_init_projectile(6, opt10=True, body_vel_x_q12=7566 * 4096)
        self.assertEqual((spd, d, fspd), (27566, (27566, 0, 0), 27566))

        # Exact 32767 / 32768 wrap boundary through retail initProjectile (0x8002D740)
        self.assertEqual(
            self._run_init_projectile(6, opt10=True, body_vel_x_q12=12767 * 4096),
            (32767, (32767, 0, 0), 32767),
        )
        self.assertEqual(
            self._run_init_projectile(6, opt10=True, body_vel_x_q12=12768 * 4096),
            (32768, (-32768, 0, 0), 32768),
        )

        # Chained with opt12 vortex launch (body vel=143163392 Q12 = 34952 u/s), EVEN opt10=OFF wraps!
        self.assertEqual(
            self._run_init_projectile(6, opt10=False, body_vel_x_q12=143163392),
            (44952, (-20584, 0, 0), 44952),
        )

    def _run_camera(self, veh_pivot, cam_pos, view_mode=1, view_changed=0):
        vm = FullGteRetailVM(self.rom)
        vm.hooks[ADDR_TERRAIN_HEIGHT] = lambda m: (m.regs.__setitem__(2, 0), m.regs[31])[1]
        vm.hooks[ADDR_TRACE_MAP_SEGMENT] = lambda m: (m.regs.__setitem__(2, 0), m.regs[31])[1]
        add_calls = []
        vm.observers[ADDR_GTE_ADD_SCALED_Q12] = lambda m: add_calls.append(
            (
                _s32(m.regs[5]),
                (_s16(m.r16(m.regs[6])), _s16(m.r16(m.regs[6] + 2)), _s16(m.r16(m.regs[6] + 4))),
            )
        )
        cam, inp, veh = 0x80120000, 0x800D1B28, 0x80130000
        for i, v in enumerate((0, 0, 4096, 0, 4096, 0, -4096, 0, 0)):
            vm.w16(veh + 0x600 + 2 * i, v)
        for i in range(3):
            vm.w32(veh + 0x62C + 4 * i, veh_pivot[i])
            vm.w32(cam + 0x24 + 4 * i, cam_pos[i])
            vm.w32(cam + 0x30 + 4 * i, cam_pos[i])
        vm.w32(cam + 0x5C, 0)
        vm.w32(cam + 0x60, view_changed)
        vm.w32(cam + 0x64, view_mode)
        vm.w32(cam + 0x68, veh)
        vm.call(ADDR_UPDATE_PLAYER_CAMERA, cam, inp)
        new_pos = tuple(_s32(vm.r32(cam + 0x30 + 4 * i)) for i in range(3))
        return add_calls, new_pos

    def test_update_player_camera_respawn_guard_and_constructed_wraps(self):
        # 1. Normal respawn/teleport sets viewChanged=1 -> snaps directly to pivot + 520*heading
        calls, pos = self._run_camera((24000, 0, 24000), (0, -160, 0), view_mode=1, view_changed=1)
        self.assertEqual(calls, [(520, (-4096, 0, 0))])
        self.assertEqual(pos, (23480, -160, 24000))

        # 2. Constructed caller state (viewChanged=0) along +X axis at 32768:
        # VectorNormalS (0x8001E430) ITSELF wraps IR1=-32768 FIRST, reversing horizontal=(-4096,-1,0)
        # while scale=32248 is still < 32768!
        calls, pos = self._run_camera((32768, 0, 0), (0, -160, 0), view_mode=1, view_changed=0)
        self.assertEqual(calls[0], (32248, (-4096, -1, 0)))
        self.assertLess(pos[0], 0)

        # 3. Constructed caller state (viewChanged=0) along diagonal (24000,0,24000) (within LONDON/WASH spans):
        # Each component < 32768 so VectorNormalS returns positive horizontal=(2909,-1,2909),
        # and SquareRoot0(lsq)-520 = 33256 >= 32768 genuinely wraps IR0 in gteAddScaledVec16To32Q12!
        calls_ok, pos_ok = self._run_camera((23500, 0, 23500), (0, -160, 0), view_mode=1, view_changed=0)
        self.assertEqual(calls_ok[0], (32496, (2914, -1, 2914)))
        self.assertEqual(pos_ok, (23068, -164, 23174))

        calls_wrap, pos_wrap = self._run_camera((24000, 0, 24000), (0, -160, 0), view_mode=1, view_changed=0)
        self.assertEqual(calls_wrap[0], (33256, (2909, -1, 2909)))
        self.assertEqual(pos_wrap, (7284, -160, -40214))


if __name__ == "__main__":
    unittest.main()
