"""Trace the stack center, composed transform and GPU packets of two held-out draws."""

import unittest

from retail_combat_replay import ADDR_SPAWN_ENTITY, STACK, _return
from retail_render_replay import RenderVM
from test_gte_scale_boundaries import ROOT, _s16, _s32
from test_shockwave_lifecycle import ADDR_HEAP_INIT, ADDR_SOUND_INIT

IMAGES = (ROOT / "SCUS_942.49", ROOT / "build/scus_942.49")
DRAW_RING, DRAW_QUAD = 0x800285EC, 0x800302A0
PUSH_MATRIX, SET_TRANS_MATRIX = 0x8005B71C, 0x8005BBFC
VIEW, OBJECT_MATRIX = 0x80101000, 0x80101020
ORIGIN, COLOR, TEXTURE, VELOCITY = 0x80101100, 0x80101110, 0x80101120, 0x80101130
TABLE, CURSOR, PACKETS = 0x80102000, 0x80103000, 0x80104000


def put_position(vm, addr, values):
    for i, value in enumerate(values):
        vm.w16(addr + 2*i, value)


def position(vm, addr):
    return tuple(_s16(vm.r16(addr + 2*i)) for i in range(3))


def translation(vm, matrix):
    return tuple(_s32(vm.r32(matrix + 20 + 4*i)) for i in range(3))


def scene(image):
    vm = RenderVM(image.read_bytes())
    vm.call(ADDR_HEAP_INIT, 0x80150000, 0x40000)
    vm.hooks[ADDR_SOUND_INIT] = lambda m: _return(m, 0)
    for matrix in (VIEW, OBJECT_MATRIX):
        for offset in (0, 8, 16):
            vm.w16(matrix + offset, 4096)
    vm.gte_ctrl[26] = 256
    vm.w32(0x80089BF8, 256)  # orderingTableBucketCount
    vm.w32(COLOR, 0x808080)
    return vm


def spawn(vm, *args):
    for i, value in enumerate(args[4:]):
        vm.w32(STACK + 16 + 4*i, value)
    return vm.call(ADDR_SPAWN_ENTITY, *args[:4]) & 0xffffffff


@unittest.skipUnless(all(p.is_file() for p in IMAGES), "requires retail and rebuilt Rev 1")
class EffectDrawCenterTests(unittest.TestCase):
    def check_draw(self, vm, entry, entity, matrix, center_offset, expected_translation, packet_bytes):
        header_center = entity - 20
        copied, composed = [], []
        vm.observers[PUSH_MATRIX] = lambda m: copied.append(position(m, m.regs[29] + center_offset))
        vm.observers[SET_TRANS_MATRIX] = lambda m: composed.append(translation(m, m.regs[4]))

        def draw():
            copied.clear()
            composed.clear()
            for i in range(256):
                vm.w32(TABLE + i*4, 0xffffff)
            start = PACKETS & 0x1fffff
            vm.mem[start:start + packet_bytes] = bytes([0xa5]) * packet_bytes
            vm.w32(CURSOR, PACKETS)
            vm.w32(STACK + 16, VIEW)
            vm.call(entry, entity, TABLE, CURSOR, PACKETS + 4096)
            self.assertEqual(vm.r32(CURSOR) - PACKETS, packet_bytes)
            self.assertEqual(copied, [position(vm, header_center)])
            self.assertEqual(len(composed), 1)
            return (bytes(vm.mem[start:start + packet_bytes]),
                    tuple(vm.r32(TABLE + i*4) for i in range(256)))

        baseline = draw()
        self.assertEqual(composed[-1], expected_translation)
        put_position(vm, header_center, (-1357, 2468, -300))
        self.assertEqual(draw(), baseline)
        self.assertEqual(composed[-1], expected_translation)

        # CompMatrix feeds the low halfwords of the object's translation to the GTE.
        for axis in range(3):
            address = matrix + 20 + 4*axis
            vm.w32(address, vm.r32(address) + 0x10000)
        self.assertEqual(draw(), baseline)
        self.assertEqual(composed[-1], expected_translation)
        vm.w32(matrix + 20, vm.r32(matrix + 20) + 100)
        moved, buckets = draw()
        self.assertNotEqual(moved, baseline[0])
        self.assertEqual(buckets, baseline[1])
        x, y, z = expected_translation
        self.assertEqual(composed[-1], (x + 100, y, z))

    def test_ring_update_and_both_packet_paths(self):
        for image in IMAGES:
            for texture, packet_bytes in ((TEXTURE, 32*40), (0, 32*(36 + 8))):
                with self.subTest(image=image, texture=texture):
                    vm = scene(image)
                    put_position(vm, ORIGIN, (32760, 0, 768))
                    put_position(vm, VELOCITY, (28, -2, 4))
                    obj = spawn(vm, 9, ORIGIN, COLOR, 32, 2048, 128, 24, 0, VELOCITY,
                                0, texture, 1, 0, 0, 1)
                    self.assertEqual(position(vm, obj + 0xfc), (28, -2, 4))
                    vm.call(0x80028470, obj)  # updateMovingAreaEffect
                    self.assertEqual(translation(vm, obj + 0x114), (32788, -2, 772))
                    self.assertEqual(position(vm, obj - 20), (-32748, -2, 772))
                    for i, (dx, dz) in enumerate(((1024, 1024), (1024, -1024),
                                                  (-1024, -1024), (-1024, 1024))):
                        corner = vm.r32(obj + 0xe8 + 4*i)
                        self.assertEqual(position(vm, corner - 20), (_s16(-32748 + dx), -2, 772 + dz))
                    vm.w32(VIEW + 20, 32748)
                    self.check_draw(vm, DRAW_RING, obj, obj + 0x114, 64, (0, -2, 772), packet_bytes)

    def test_traveling_quad_after_spawn(self):
        for image in IMAGES:
            with self.subTest(image=image):
                vm = scene(image)
                put_position(vm, ORIGIN, (36, 8, 800))
                put_position(vm, VELOCITY, (0, 0, 4096))
                vm.w32(OBJECT_MATRIX + 20, 24)
                vm.w32(OBJECT_MATRIX + 28, 768)
                obj = spawn(vm, 29, 0, TEXTURE, OBJECT_MATRIX, ORIGIN, VELOCITY, 100, 40, 15)
                self.assertEqual(position(vm, obj - 20), (0, 0, 0))
                self.assertEqual(position(vm, obj + 44), (36, 8, 800))
                self.check_draw(vm, DRAW_QUAD, obj, obj + 4, 32, (24, 0, 768), 40)


if __name__ == "__main__":
    unittest.main()
