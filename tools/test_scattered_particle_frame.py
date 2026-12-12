"""Trace the scattered particle's two outgoing vectors through the native entity initializer."""
import csv
import unittest

from compare_tm3_versions import parse_psx_exe
from test_gte_scale_boundaries import ROOT, _s16
from test_shockwave_lifecycle import ScratchpadRetailVM

IMAGES = (("rev1_address", ROOT / "SCUS_942.49"), ("us10_address", ROOT / "build/us10/scus_942.49"),
          ("opm_address", ROOT / "build/opm17/SAMP.USA"))


WORLD = ROOT / "WORLDS/HOLLYWD.TER"


class ParticleFrameVM(ScratchpadRetailVM):
    def __init__(self, image):
        super().__init__(image)
        self.frame = None
        self.accesses = set()

    def _buf_off(self, address):
        if self.frame is not None and self.frame + 32 <= address < self.frame + 60:
            self.accesses.add(address - self.frame)
        return super()._buf_off(address)


@unittest.skipUnless(WORLD.is_file() and all(p.is_file() for _, p in IMAGES),
                     "requires all three resident images and the Hollywood terrain")
class ScatteredParticleFrameTests(unittest.TestCase):
    def test_sprite_caller_and_burst_initializer(self):
        with (ROOT / "versions/opm17/functions.csv").open() as f:
            rows = list(csv.DictReader(f))
        for column, path in IMAGES:
            fn = {r["rev1_symbol"]: int(r[column], 16) for r in rows if r[column]}
            for seed, width in ((1, 16), (7, 96), (321, 32767)):
                with self.subTest(image=column, seed=seed):
                    self.check_spawn(ParticleFrameVM.from_executable(parse_psx_exe(path)), fn, seed, width)

    def check_spawn(self, vm, fn, seed, width):
        terrain, emitter = 0x80110000, 0x801B0040
        world = WORLD.read_bytes()
        vm.mem[vm._off(terrain):vm._off(terrain) + len(world)] = world
        self.assertEqual(vm.call(fn["prepareTerrain"], terrain, len(world), max_steps=2000000), len(world))
        origin = (32765, 13, -32765)
        for i, coord in enumerate(origin):
            vm.w16(emitter - 20 + 2 * i, coord)
        vm.w16(emitter + 14, width)
        vm.w8(emitter + 7, 255)
        vm.call(fn["initializeHeapFreeList"], 0x801C0000, 0x10000)
        vm.call(fn["setGameRandomState"], seed)

        frames, args, particles = [], [], []

        def enter(machine):
            machine.frame = machine.regs[29] - 80
            frames.append(machine.frame)
            machine.observers[machine.regs[31]] = leave

        def leave(machine):
            machine.frame = None

        def spawn(machine):
            args.append(tuple(machine.regs[4:8]))

        vm.observers[fn["spawnScatteredRisingParticle"]] = enter
        vm.observers[fn["spawnEntity"]] = spawn
        vm.observers[fn["initializeBurstParticle"]] = lambda m: particles.append(m.regs[4])
        vm.call(fn["updateSpriteEffect"], emitter)
        frame, = frames
        self.assertIsNone(vm.frame)
        self.assertEqual(args, [(4, 5, frame + 40, frame + 32)])
        # Both three-halfword vectors and the first saved register are accessed.
        self.assertEqual(vm.accesses, {32, 34, 36, 40, 42, 44, 56})
        particle, = particles

        rng1 = (seed * 0x41c64e6d + 12345) & 0xffffffff
        rng2 = (rng1 * 0x41c64e6d + 12345) & 0xffffffff
        self.assertEqual(vm.call(fn["getGameRandomState"]) & 0xffffffff, rng2)
        speed, spread = max(width * 4, 128), max(width // 2, 32)
        velocity = _s16(((rng1 >> 16) & 32767) % (speed // 2) - speed)
        offset = ((rng2 >> 16) & 32767) % spread - spread // 2
        quarter = offset // 4 if offset >= 0 else -((-offset) // 4)
        expected = (0, (velocity * 136 + 2048) >> 12, 0, 1,
                    _s16(origin[0] + offset), _s16(origin[1] + quarter - width // 2),
                    _s16(origin[2] + offset))
        self.assertEqual(tuple(_s16(vm.r16(particle + 2 * i)) for i in range(7)), expected)
