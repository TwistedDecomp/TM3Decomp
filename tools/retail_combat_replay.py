"""Replay Rev 1's battle loop with shipped terrain and car data.

Feed each pair of digital pad masks to the normal controller decoder. Level/car
selection and initial placement are fixture inputs. The scheduled pickup uses
the ordinary spawn, grid, and collection paths. The VM supplies RAM for SPU
register accesses, acknowledges DMA/image transfers and supplies a frame clock.
It does not synthesize sound, rasterize or run BIOS interrupts.
"""

import struct
from dataclasses import dataclass

from test_entry_point_boundaries import (
    ADDR_DISPATCH_COLLISION, ADDR_INIT_WEAPON_TABLES, ADDR_SPAWN_ENTITY, FullGteRetailVM,
)
from test_gte_scale_boundaries import ROOT, VEH_CONTACTS, VEH_HEALTH, _s32

BATTLE_STATE = 0x800D2CB0
FRAME_NUMBER = 0x800895A8
INPUT_PACKETS = 0x800D1A00
INPUT_SLOTS = 0x800D1B28
PLAYER_VIEWS = 0x800D1BE8
FRAME_LOOP = 0x8003A910
FRAME_BACKEDGE = 0x8003AF94
SOUND_UPDATE_CALL = 0x8003AC70
STACK = 0x801F0000
TERRAIN = 0x800E0000
CAR = 0x80160000
POSITION = 0x80180000
DIRECTION = POSITION + 8
PICKUP = POSITION + 0x30
HEAP = 0x80181000

# One row per frame, positive logic. The PSX serial packet is active low.
HOLLYWOOD_INPUTS = (
    (0x0080, 0), (0x0082, 0), (0x0082, 0), (0x0082, 0), (0x0082, 0),
    (0x0080, 0), (0x0080, 0), (0x2000, 0x8000), (0x2000, 0x8000),
    (0, 0x8000), (0, 0), (0, 0),
)


class CombatVM(FullGteRetailVM):
    def __init__(self, image):
        super().__init__(image)
        self.spu_registers = bytearray(512)

    def _buf_off(self, addr):
        if 0x1F801C00 <= addr < 0x1F801E00:
            return self.spu_registers, addr - 0x1F801C00
        return super()._buf_off(addr)


@dataclass(frozen=True)
class VehicleFrame:
    pivot: tuple
    health: int
    wheel_velocity: tuple


@dataclass(frozen=True)
class CombatFrame:
    number: int
    vehicles: tuple
    buttons: tuple  # (held, pressed, released) for each human slot
    cameras: tuple  # (position, forward axis) for each viewport
    camera_mac: tuple  # MAC1..3 at the end of the viewport loop
    spawned: tuple  # entity kinds, including the scheduled pickup
    pairs: tuple  # candidate pairs at the dispatcher, in grid order
    visits: tuple  # (requested entry address, count), in address order
    damage: tuple  # (target player, source player or None, signed amount)


def _read(vm, address, fmt):
    memory, offset = vm._buf_off(address)
    return struct.unpack_from(fmt, memory, offset)


def _load_asset(vm, path, start, end):
    data = (ROOT / path).read_bytes()
    if start + len(data) > end:
        raise ValueError(f"{path} exceeds fixture allocation")
    memory, offset = vm._buf_off(start)
    memory[offset:offset + len(data)] = data
    return len(data)


def _return(vm, value):
    vm.regs[2] = value
    return vm.regs[31]


def replay(vm, views, recording=HOLLYWOOD_INPUTS, pickup_frame=5, trace_entries=(), render=False,
           prepare_scene=None):
    """Return a frame trace for one human vs CPU or two locally controlled cars."""
    if views not in (1, 2):
        raise ValueError("expected one or two viewports")
    for entry in (0x80057848, 0x80057AF4, 0x8006160C, 0x800615AC):
        # DrawSync, LoadImage, SpuSetTransferStartAddr, SpuWrite
        vm.hooks[entry] = lambda m: _return(m, 0)
    vm.hooks[0x8006169C] = lambda m: _return(m, 1)  # SpuIsTransferCompleted
    vm.hooks[0x8005F86C] = lambda m: _return(m, m.r32(FRAME_NUMBER))  # VSync
    vm.hooks[0x80063D50] = lambda m: _return(m, 6 if m.regs[4] >> 4 < views else 0)
    vm.hooks[0x80063E1C] = lambda m: _return(m, 0)  # standard digital pad

    vm.call(0x8004A078, HEAP, 0x5C000)
    vm.w32(BATTLE_STATE, views)
    vm.w32(BATTLE_STATE + 8, views)
    vm.w32(BATTLE_STATE + 12, 2 - views)
    vm.w32(BATTLE_STATE + 16, 2)
    for player in range(2):
        for profile in range(3):
            vm.call(0x80043F24, BATTLE_STATE, player, profile)
    vm.call(ADDR_INIT_WEAPON_TABLES)
    vm.call(0x80048744, TERRAIN, _load_asset(vm, "WORLDS/HOLLYWD.TER", TERRAIN, CAR),
            max_steps=1000000)
    vm.call(0x80048688, CAR, _load_asset(vm, "CARS/AUGER.CAR", CAR, POSITION),
            max_steps=1000000)

    if render:
        # InitGeom after the kernel patch and CP0 enable, then retail viewport setup.
        vm.call(0x8005B1C4)
        vm.call(0x8003DB00, 0x8008AAF0)

    cars = []
    vm.w16(DIRECTION + 4, 4096)
    for player in range(2):
        vm.w16(POSITION + 4, player * 600)
        # Fifth through seventh variadic arguments on the o32 caller's stack.
        vm.w32(STACK + 16, 1 if player < views else 2)
        vm.w32(STACK + 20, POSITION)
        vm.w32(STACK + 24, DIRECTION)
        cars.append(vm.call(ADDR_SPAWN_ENTITY, 0, 0, player, player) & 0xFFFFFFFF)
        vm.w32(PLAYER_VIEWS + player * 0x6C + 0x64, 1)
    if prepare_scene is not None:
        prepare_scene(vm, cars)
    player_id = {car: index for index, car in enumerate(cars)}
    player_id[0] = None

    vm.w32(BATTLE_STATE + 0x90, 3)  # normal battle playback mode
    for player in range(views):
        vm.w8(0x800895B0 + player, player << 4)  # ports remembered before entering main

    # Stop after main increments its frame counter, before it takes the backedge.
    vm.hooks[FRAME_BACKEDGE] = lambda m: 0x80000000
    frames = []
    spawned, pairs, damage, camera_mac = [], [], [], []
    vm.observers[ADDR_SPAWN_ENTITY] = lambda m: spawned.append(m.regs[4])
    vm.observers[ADDR_DISPATCH_COLLISION] = lambda m: pairs.append(
        (m.r32(m.regs[4]), m.r32(m.regs[5])))
    vm.observers[0x80023ADC] = lambda m: damage.append(
        (player_id[m.regs[4]], player_id[m.regs[5]], _s32(m.regs[6])))
    vm.observers[SOUND_UPDATE_CALL] = lambda m: camera_mac.extend(m.gte[25:28])

    counts = dict.fromkeys(sorted(trace_entries), 0)
    def count_visits(addr, observer):
        def on_entry(machine):
            counts[addr] += 1
            if observer:
                observer(machine)
        return on_entry

    for addr in counts:
        vm.observers[addr] = count_visits(addr, vm.observers.get(addr))

    for index, masks in enumerate(recording):
        spawned.clear()
        pairs.clear()
        damage.clear()
        camera_mac.clear()
        counts.update(dict.fromkeys(counts, 0))
        for player, buttons in enumerate(masks):
            packet = INPUT_PACKETS + player * 34
            vm.w8(packet + 1, 0x41)
            vm.w8(packet + 2, ~buttons >> 8)
            vm.w8(packet + 3, ~buttons)
        if index == pickup_frame:
            memory, offset = vm._buf_off(PICKUP)
            struct.pack_into("<IhhhhBBBBi", memory, offset, 2, 0, -48, 600, 0, 0, 1, 25, 0, -1)
            vm.call(ADDR_SPAWN_ENTITY, 2, PICKUP)

        # main's loop live-ins: state, input array, renderFrame, constant one.
        vm.regs[20], vm.regs[22], vm.regs[23], vm.regs[30] = BATTLE_STATE, INPUT_SLOTS, int(render), 1
        vm.call(FRAME_LOOP, max_steps=5000000 if render else 1000000)
        vehicles = tuple(VehicleFrame(_read(vm, car + 0x62C, "<3i"), vm.r32(car + VEH_HEALTH),
                                      _read(vm, car + VEH_CONTACTS + 0x20, "<3i"))
                         for car in cars)
        inputs = tuple((vm.r16(slot), vm.r16(slot + 8), vm.r16(slot + 10))
                       for slot in (INPUT_SLOTS + p * 24 for p in range(views)))
        cameras = tuple((_read(vm, view + 0x30, "<3i"), _read(vm, view + 0x10, "<3h"))
                        for view in (PLAYER_VIEWS + p * 0x6C for p in range(views)))
        frames.append(CombatFrame(vm.r32(FRAME_NUMBER), vehicles, inputs, cameras,
                                  tuple(camera_mac), tuple(spawned), tuple(pairs), tuple(counts.items()), tuple(damage)))
    return frames
