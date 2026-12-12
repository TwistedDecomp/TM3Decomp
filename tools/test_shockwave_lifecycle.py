"""End-to-end retail shockwave healing lifecycle tests against SCUS_942.49.

Entry points executed (unmodified retail SCUS_942.49 MIPS-I + GTE instructions):
  - func_8004A078 (0x8004A078): retail heap initialization
  - func_8002F76C (0x8002F76C): Remote Bomb detonation destructor -> spawnEntity(9, ...)
    -> func_800280FC -> spawnCollisionCorners (4 kind-16 corners)
  - destroyRingProjectile (0x800326FC): Ring projectile destructor -> spawnEntity(9, ...)
  - func_8004AB6C (0x8004AB6C): retail per-frame update using scratchpad stack
    (checkEntityGridCollisions -> func_8004A698 -> func_8004AAA8(activeEntityList)
     -> updateMovingAreaEffect / func_8004AA0C / func_8004A508)
  - Real collision, hit-list, impulse, damage, and heap callees:
    checkEntityPairCollision (0x8004B47C), dispatchEntityCollision (0x8004A7A4),
    applyRingContactDamage (0x8004B0A0), insertUniqueEntity (0x80028BA4),
    func_80028C28 (0x80028C28), applyContactImpulse (0x80033E68),
    applyVehicleDamage (0x80023ADC), allocateHeapBlock (0x8004A0F8),
    freeHeapBlock (0x8004A1F0).

Callees hooked (non-collision audio/visual/HUD/AI side effects only):
  - 0x800388D8 (kind-22 sound entity initialize): returns 0 to avoid SPU MMIO
  - 0x800471D4 (isBattleVehicleRegistered): returns 0 (avoids ammo table lookup)
  - 0x8002F3C4 (ground scorch visual), 0x8002F488 (castGroundEffectRays): no-op
  - 0x8004745C (triggerRumble), 0x80026030 (damage flash),
    0x8001A5E8 (considerDamageSourceAsTarget): no-op
  - 0x80023744 (explodeVehicle): records explosion without spawning debris
  - 0x8010E000 (synthetic vehicle update callback): moves vehicle position for
    entering-from-outside tests (stationary cases use update=0).

Comparison basis:
  - Executes unmodified retail SCUS_942.49 code and compares observed dispatch frames,
    entity radii, damage/heal HP deltas, health cap clamping, duplicate-hit gating,
    and removal frame against expected values.
"""

import struct
import unittest

from test_gte_scale_boundaries import (
    ADDR_APPLY_RING_CONTACT,
    ADDR_IMPULSE_THRESHOLDS,
    EH_POS,
    EH_SIZE,
    MipsGteVM,
    RING_DAMAGE,
    ROM_PATH,
    RUNTIME_IMPULSE_THRESHOLDS,
    VEH_HEALTH,
    VEH_MAX_HEALTH,
    VEH_MODE,
    _s16,
    _s32,
    _u32,
)

# Verified retail addresses in SCUS_942.49
ADDR_HEAP_INIT = 0x8004A078
ADDR_ALLOC_HEAP = 0x8004A0F8
ADDR_LIST_INSERT = 0x8004A2C4
ADDR_TICK = 0x8004AB6C
ADDR_REMOTE_DESTROY = 0x8002F76C
ADDR_RING_PROJ_DESTROY = 0x800326FC
ADDR_APPLY_VEHICLE_DAMAGE = 0x80023ADC

# Non-collision visual/audio/HUD hooks
ADDR_SOUND_INIT = 0x800388D8
ADDR_IS_VEH_REGISTERED = 0x800471D4
ADDR_GROUND_SCORCH = 0x8002F3C4
ADDR_CAST_RAYS = 0x8002F488
ADDR_TRIGGER_RUMBLE = 0x8004745C
ADDR_DAMAGE_FLASH = 0x80026030
ADDR_CONSIDER_TARGET = 0x8001A5E8
ADDR_EXPLODE_VEHICLE = 0x80023744

# Globals in SCUS_942.49
ADDR_ACTIVE_ENTITY_LIST = 0x800896BC
ADDR_ATTACHED_ENTITY_LIST = 0x800896C0
ADDR_ACTIVE_COLLISION_CELLS = 0x800896C4
ADDR_TILE_MAP_PTR = 0x80089AC0
ADDR_RENDER_DATA_PTR = 0x80089B3C
ADDR_REMOTE_RADIAL = 0x80089B78
ADDR_REMOTE_LIFT = 0x80089B7C
ADDR_PROJ_RING_RADIAL = 0x80089B58
ADDR_PROJ_RING_LIFT = 0x80089B5C
ADDR_BATTLE_STATE = 0x800D2CB0

# Struct offsets verified from SCUS_942.49
TILEMAP_TILES_OFF = 0x283C
MAPTILE_SIZE = 0x38
MAPTILE_NEIGHBORS_OFF = 0x18
EH_KIND = 0
EH_NEXT = 8
EH_COLLISION_RADIUS = 24
EH_HAS_COLLISION = 36
EH_UPDATE = 40
VEH_PLAYER_INDEX = 0xF50
RING_PLAYER_HIT = 0xA0

# Shipped vehicle collision radii computed from CARS/*.CAR via setupVehicleContacts
RADIUS_CLUB_KID = 144
RADIUS_DARKSIDE = 308


class ScratchpadRetailVM(MipsGteVM):
    """MipsGteVM extended with 1 KiB PSX scratchpad RAM and non-intrusive PC observers."""

    def __init__(self, image_bytes):
        super().__init__(image_bytes)
        self.scratch = bytearray(0x400)
        self.observers = {}
        self.gp = 0x800894C0

    @classmethod
    def from_executable(cls, exe):
        """Load a parsed TM3 resident image at its header address and use its startup GP."""
        if exe.gp is None:
            raise ValueError("unable to determine executable GP")
        image = bytes(0x800 + exe.t_addr - 0x80010000) + exe.data[0x800:0x800 + exe.t_size]
        vm = cls(image)
        vm.gp = exe.gp
        return vm

    def _buf_off(self, addr):
        a = addr & 0xFFFFFFFF
        if 0x1F800000 <= a < 0x1F800400:
            return self.scratch, a & 0x3FF
        return self.mem, self._off(addr)

    def r8(self, a):
        b, o = self._buf_off(a)
        return b[o]

    def r16(self, a):
        b, o = self._buf_off(a)
        return struct.unpack_from("<H", b, o)[0]

    def r32(self, a):
        b, o = self._buf_off(a)
        return struct.unpack_from("<I", b, o)[0]

    def w8(self, a, v):
        b, o = self._buf_off(a)
        b[o] = v & 0xFF

    def w16(self, a, v):
        b, o = self._buf_off(a)
        struct.pack_into("<H", b, o, v & 0xFFFF)

    def w32(self, a, v):
        b, o = self._buf_off(a)
        struct.pack_into("<I", b, o, v & 0xFFFFFFFF)

    def fetch_instruction(self, pc):
        return self.r32(pc)

    def call(self, entry, a0=0, a1=0, a2=0, a3=0, max_steps=200000):
        self.regs[4], self.regs[5] = _u32(a0), _u32(a1)
        self.regs[6], self.regs[7] = _u32(a2), _u32(a3)
        self.regs[28] = self.gp
        self.regs[29] = 0x801F0000
        self.regs[31] = 0x80000000
        pc = entry
        for _ in range(max_steps):
            if pc == 0x80000000:
                return _s32(self.regs[2])
            if pc in self.observers:
                self.observers[pc](self)
            if pc in self.hooks:
                pc = self.hooks[pc](self)
                continue
            insn = self.fetch_instruction(pc)
            nxt = self.exec_insn(insn, pc)
            if nxt is not None:
                self.exec_insn(self.fetch_instruction(pc + 4), pc + 4)
                pc = nxt
            else:
                pc = _u32(pc + 4)
        raise RuntimeError(f"Execution limit exceeded at {pc:#x}")


def build_linked_tilemap(vm, map_addr, lo=24, hi=40):
    """Build a contiguous [lo, hi) x [lo, hi) TileMap linked identically to linkTileNeighbors()."""
    for r in range(64):
        for c in range(64):
            vm.w16(map_addr + (r * 64 + c) * 2, 0xFFFF)
    tiles_base = map_addr + TILEMAP_TILES_OFF
    idx = 0
    for r in range(lo, hi):
        for c in range(lo, hi):
            vm.w16(map_addr + (r * 64 + c) * 2, idx)
            idx += 1
    offsets = ((1, -1), (1, 0), (1, 1), (0, 1))
    for r in range(lo, hi):
        for c in range(lo, hi):
            ti = vm.r16(map_addr + (r * 64 + c) * 2)
            taddr = tiles_base + ti * MAPTILE_SIZE
            for d, (dc, dr) in enumerate(offsets):
                nr, nc = r + dr, c + dc
                if 0 <= nr < 64 and 0 <= nc < 64:
                    adj = vm.r16(map_addr + (nr * 64 + nc) * 2)
                else:
                    adj = 0xFFFF
                vm.w32(
                    taddr + MAPTILE_NEIGHBORS_OFF + 4 * d,
                    (tiles_base + adj * MAPTILE_SIZE) if adj != 0xFFFF else 0,
                )
    vm.w32(ADDR_TILE_MAP_PTR, map_addr)


def is_in_active_list(vm, target_hdr):
    cur = vm.r32(ADDR_ACTIVE_ENTITY_LIST)
    while cur:
        if cur == target_hdr:
            return True
        cur = vm.r32(cur + EH_NEXT)
    return False


@unittest.skipUnless(ROM_PATH.exists(), "SCUS_942.49 retail image not present")
class ShockwaveHealingLifecycleTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rom = ROM_PATH.read_bytes()

    def _simulate_remote_bomb(
        self,
        ring_origin,
        veh_start,
        veh_vel=(0, 0, 0),
        veh_radius=RADIUS_CLUB_KID,
        start_hp=3000,
        max_hp=4096,
        player_index=0,
        self_owned=True,
        move_after_first_hit=None,
        spawner="remote_bomb",
    ):
        vm = ScratchpadRetailVM(self.rom)
        vm.call(ADDR_HEAP_INIT, 0x80150000, 0x40000)
        build_linked_tilemap(vm, 0x80110000)
        vm.w32(ADDR_RENDER_DATA_PTR, 0x8010F000)
        # Shipped weapon_tables_init.c values
        vm.w32(ADDR_REMOTE_RADIAL, 0x800)
        vm.w32(ADDR_REMOTE_LIFT, 0x794)
        vm.w32(ADDR_PROJ_RING_RADIAL, 0x800)
        vm.w32(ADDR_PROJ_RING_LIFT, 0x7D0)
        for i, th in enumerate(RUNTIME_IMPULSE_THRESHOLDS):
            vm.w32(ADDR_IMPULSE_THRESHOLDS + 4 * i, th)
        vm.w32(ADDR_ACTIVE_ENTITY_LIST, 0)
        vm.w32(ADDR_ATTACHED_ENTITY_LIST, 0)
        vm.w32(ADDR_ACTIVE_COLLISION_CELLS, 0)
        vm.w32(ADDR_BATTLE_STATE + 0x10, 0)

        veh_hdr = vm.call(ADDR_ALLOC_HEAP, EH_SIZE + 0x1134)
        veh_ent = veh_hdr + EH_SIZE
        vm.w32(veh_hdr + EH_KIND, 0)
        vm.w32(veh_hdr + EH_COLLISION_RADIUS, veh_radius)
        for i in range(3):
            vm.w16(veh_hdr + EH_POS + 2 * i, veh_start[i])
        vm.w32(veh_hdr + EH_HAS_COLLISION, 1)
        veh_upd_hook = 0x8010E000
        vel = list(veh_vel)
        if any(vel):
            vm.w32(veh_hdr + EH_UPDATE, veh_upd_hook)
            vm.hooks[veh_upd_hook] = lambda m: (
                [
                    m.w16(veh_hdr + EH_POS + 2 * i, _s16(m.r16(veh_hdr + EH_POS + 2 * i)) + vel[i])
                    for i in range(3)
                ],
                m.regs[31],
            )[1]
        vm.w8(veh_ent + VEH_MODE, 1)
        vm.w32(veh_ent + VEH_PLAYER_INDEX, player_index)
        vm.w32(veh_ent + VEH_HEALTH, start_hp)
        vm.w32(veh_ent + VEH_MAX_HEALTH, max_hp)
        vm.call(ADDR_LIST_INSERT, veh_hdr, ADDR_ACTIVE_ENTITY_LIST)

        # Hook non-collision audio/visual/HUD side effects only
        vm.hooks[ADDR_SOUND_INIT] = lambda m: (m.regs.__setitem__(2, 0), m.regs[31])[1]
        vm.hooks[ADDR_IS_VEH_REGISTERED] = lambda m: (m.regs.__setitem__(2, 0), m.regs[31])[1]
        vm.hooks[ADDR_GROUND_SCORCH] = lambda m: m.regs[31]
        vm.hooks[ADDR_CAST_RAYS] = lambda m: m.regs[31]
        vm.hooks[ADDR_TRIGGER_RUMBLE] = lambda m: m.regs[31]
        vm.hooks[ADDR_DAMAGE_FLASH] = lambda m: m.regs[31]
        vm.hooks[ADDR_CONSIDER_TARGET] = lambda m: m.regs[31]
        vm.hooks[ADDR_EXPLODE_VEHICLE] = lambda m: m.regs[31]

        # Non-intrusive observers to record every contact dispatch and damage call
        cur_frame = [0]
        ring_contacts = []
        damage_calls = []

        def on_ring_contact(m):
            ring_contacts.append((cur_frame[0], _u32(m.regs[4]), _u32(m.regs[5])))

        def on_vehicle_damage(m):
            damage_calls.append((cur_frame[0], _u32(m.regs[4]), _s32(m.regs[6])))

        vm.observers[ADDR_APPLY_RING_CONTACT] = on_ring_contact
        vm.observers[ADDR_APPLY_VEHICLE_DAMAGE] = on_vehicle_damage

        # Frame 0: vehicle registers in grid, then weapon detonates
        vm.call(ADDR_TICK)
        src_hdr = 0x8010E100
        src_ent = src_hdr + EH_SIZE
        for i in range(3):
            vm.w16(src_hdr + EH_POS + 2 * i, ring_origin[i])
        if spawner == "remote_bomb":
            vm.w32(src_ent + 0, 0)  # GroundEffect.variant = 0 (Remote Bomb)
            vm.w32(src_ent + 48, veh_ent if self_owned else 0)
            vm.call(ADDR_REMOTE_DESTROY, src_ent)
        elif spawner == "ring_projectile":
            vm.w32(src_ent + 0xA0, veh_ent if self_owned else 0)
            vm.call(ADDR_RING_PROJ_DESTROY, src_ent)
        else:
            raise ValueError(spawner)

        ring_hdr = vm.r32(ADDR_ACTIVE_ENTITY_LIST)
        self.assertEqual(vm.r32(ring_hdr + EH_KIND), 9)
        ring_ent = ring_hdr + EH_SIZE
        ring_pos = tuple(_s16(vm.r16(ring_hdr + EH_POS + 2 * i)) for i in range(3))

        frames = []
        removed_frame = None
        moved = False
        for frame in range(1, 24):
            cur_frame[0] = frame
            alive_pre = is_in_active_list(vm, ring_hdr)
            rad_pre = _s32(vm.r32(ring_hdr + EH_COLLISION_RADIUS)) if alive_pre else None
            hp_pre = _s32(vm.r32(veh_ent + VEH_HEALTH))
            pos_pre = tuple(_s16(vm.r16(veh_hdr + EH_POS + 2 * i)) for i in range(3))
            vm.call(ADDR_TICK)
            alive_post = is_in_active_list(vm, ring_hdr)
            hp_post = _s32(vm.r32(veh_ent + VEH_HEALTH))
            if alive_pre and not alive_post:
                removed_frame = frame
            frames.append(
                {
                    "frame": frame,
                    "ring_radius_pre": rad_pre,
                    "veh_pos_pre": pos_pre,
                    "hp_pre": hp_pre,
                    "hp_post": hp_post,
                    "alive_post": alive_post,
                }
            )
            if move_after_first_hit is not None and not moved and damage_calls:
                for i in range(3):
                    vm.w16(veh_hdr + EH_POS + 2 * i, move_after_first_hit[i])
                vel[:] = [0, 0, 0]
                moved = True

        return {
            "ring_pos": ring_pos,
            "ring_contacts": ring_contacts,
            "damage_calls": damage_calls,
            "frames": frames,
            "final_hp": _s32(vm.r32(veh_ent + VEH_HEALTH)),
            "removed_frame": removed_frame,
            "player_hit_flag": _s32(vm.r32(ring_ent + RING_PLAYER_HIT + 4 * player_index)),
            "init_damage": _s32(vm.r32(ring_ent + RING_DAMAGE)),
        }

    def test_stationary_distances_1024_2048_2560_and_3072(self):
        # 1. dist = 1024: normal damage on frame 4 (pre_ringR=1152, 1152+144=1296 > 1024)
        # Note: func_8002F76C subtracts 0x20 from y, so bomb at (0,32,0) spawns ring at (0,0,0).
        r1024 = self._simulate_remote_bomb((0, 32, 0), (1024, 0, 0))
        self.assertEqual(r1024["ring_pos"], (0, 0, 0))
        self.assertEqual(r1024["init_damage"], 997)
        self.assertEqual(len(r1024["damage_calls"]), 1)
        self.assertEqual(r1024["damage_calls"][0][0], 4)
        self.assertEqual(r1024["damage_calls"][0][2], 499)
        self.assertEqual(r1024["final_hp"], 2501)
        self.assertEqual(r1024["removed_frame"], 21)

        # 2. dist = 2048: exact zero-damage boundary dispatches on frame 9 (pre_ringR=1920)
        r2048 = self._simulate_remote_bomb((0, 32, 0), (2048, 0, 0))
        self.assertEqual(len(r2048["damage_calls"]), 1)
        self.assertEqual(r2048["damage_calls"][0][0], 9)
        self.assertEqual(r2048["damage_calls"][0][2], 0)
        self.assertEqual(r2048["final_hp"], 3000)
        self.assertEqual(r2048["removed_frame"], 21)

        # 3. dist = 2560: self-owned Remote Bomb HEALS +249 HP on frame 15 (pre_ringR=2496)
        r2560 = self._simulate_remote_bomb((0, 32, 0), (2560, 0, 0), player_index=2, self_owned=True)
        self.assertEqual(len(r2560["damage_calls"]), 1)
        self.assertEqual(r2560["damage_calls"][0][0], 15)
        self.assertEqual(r2560["damage_calls"][0][2], -249)
        self.assertEqual(r2560["final_hp"], 3249)
        self.assertEqual(r2560["removed_frame"], 21)

        # 4a. dist = 3072 along +X axis: cell (35,32) is 2 cells away from corners in col 33 -> grid-blocked
        r3072_axis = self._simulate_remote_bomb((0, 32, 0), (3072, 0, 0))
        self.assertEqual(r3072_axis["damage_calls"], [])
        self.assertEqual(r3072_axis["ring_contacts"], [])
        self.assertEqual(r3072_axis["final_hp"], 3000)
        self.assertEqual(r3072_axis["removed_frame"], 21)

        # 4b. dist = 3072 diagonally at (2172, 0, 2172): cell (34,34) is (+1,+1) neighbor of Corner 0 (33,33)
        # Dispatches on frame 20 (pre_ringR=2976, 2976+144=3120 > 3072) and HEALS +493 HP!
        r3072_diag = self._simulate_remote_bomb((0, 32, 0), (2172, 0, 2172))
        self.assertEqual(len(r3072_diag["damage_calls"]), 1)
        self.assertEqual(r3072_diag["damage_calls"][0][0], 20)
        self.assertEqual(r3072_diag["damage_calls"][0][2], -493)
        self.assertEqual(r3072_diag["final_hp"], 3493)
        self.assertEqual(r3072_diag["removed_frame"], 21)

        # 4c. Darkside (vehR=308) on frame 21 (last pre-removal collision frame, pre_ringR=3072)
        # at (2380, 0, 2380) (gteVecLength=3357, cell (34,34)): HEALS +637 HP!
        r_darkside = self._simulate_remote_bomb(
            (0, 32, 0), (2380, 0, 2380), veh_radius=RADIUS_DARKSIDE, start_hp=3000, max_hp=12288
        )
        self.assertEqual(len(r_darkside["damage_calls"]), 1)
        self.assertEqual(r_darkside["damage_calls"][0][0], 21)
        self.assertEqual(r_darkside["damage_calls"][0][2], -637)
        self.assertEqual(r_darkside["final_hp"], 3637)
        self.assertEqual(r_darkside["removed_frame"], 21)

    def test_entering_from_outside_health_cap_and_single_hit_gate(self):
        # 1. Vehicle driving inward from x=3600 at -40/frame enters corner-adjacent cell (34,32)
        # while ring is expanded past 2048 -> heals +401 HP on frame 18, never damaged later.
        r_enter = self._simulate_remote_bomb((0, 32, 0), (3600, 0, 0), veh_vel=(-40, 0, 0))
        self.assertEqual(len(r_enter["damage_calls"]), 1)
        self.assertEqual(r_enter["damage_calls"][0][0], 18)
        self.assertEqual(r_enter["damage_calls"][0][2], -401)
        self.assertEqual(r_enter["final_hp"], 3401)
        self.assertEqual(r_enter["removed_frame"], 21)

        # 2. Health cap clamp: 3950 + 249 = 4199 -> clamped to maxHealth 4096 (+146 HP)
        r_cap = self._simulate_remote_bomb((0, 32, 0), (2560, 0, 0), start_hp=3950, max_hp=4096)
        self.assertEqual(r_cap["damage_calls"][0][2], -249)
        self.assertEqual(r_cap["final_hp"], 4096)

        # 3. Single ring CANNOT damage then heal the same vehicle: hitMode=1 sets playerHit[player]=1
        # on frame 4 at dist=1024; even after moving to dist=2560, no second applyVehicleDamage runs.
        r_double = self._simulate_remote_bomb(
            (0, 32, 0), (1024, 0, 0), move_after_first_hit=(2560, 0, 0)
        )
        self.assertEqual(len(r_double["damage_calls"]), 1)
        self.assertEqual(r_double["damage_calls"][0][0], 4)
        self.assertEqual(r_double["final_hp"], 2501)
        # Subsequent frames STILL dispatch applyRingContactDamage, which returns 0 on playerHit gate
        self.assertGreater(len(r_double["ring_contacts"]), 1)

        # 4. Also verify destroyRingProjectile (0x800326FC, init_damage=1012) heals +253 HP at dist=2560
        r_proj = self._simulate_remote_bomb(
            (0, 0, 0), (2560, 0, 0), spawner="ring_projectile"
        )
        self.assertEqual(r_proj["init_damage"], 1012)
        self.assertEqual(r_proj["damage_calls"][0][0], 15)
        self.assertEqual(r_proj["damage_calls"][0][2], -253)
        self.assertEqual(r_proj["final_hp"], 3253)
        self.assertEqual(r_proj["removed_frame"], 21)


if __name__ == "__main__":
    unittest.main()
