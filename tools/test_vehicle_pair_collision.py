"""Execute the vehicle pair solver on two seeded contact boxes in Rev 1 and the rebuild."""
import unittest

from test_entry_point_boundaries import FullGteRetailVM
from test_gte_scale_boundaries import CP_IMPULSE, CP_SIZE, ROOT, VEH_CONTACTS, _s16, _s32
from test_shockwave_lifecycle import ADDR_HEAP_INIT

FIRST, SECOND = 0x80100000, 0x80102000
SOLVER = 0x8002262C
BOUNDS, FACE_CENTERS, TRANSFORM = 0x3A8, 0x5D0, 0x600
CHARACTER, HISTORY = 0xF58, 0x111C
HELD = (111, 222, 333)
IMAGES = (ROOT / "SCUS_942.49", ROOT / "build/scus_942.49")


def short_vector(vm, address, values):
    for i, value in enumerate(values):
        vm.w16(address + 2 * i, value)


def contact(vehicle, corner):
    return vehicle + VEH_CONTACTS + corner * CP_SIZE


def impulses(vm, vehicle):
    return [tuple(_s32(vm.r32(contact(vehicle, i) + CP_IMPULSE + 4 * axis))
                  for axis in range(3)) for i in range(8)]


def pair(image, spacing):
    vm = FullGteRetailVM(image.read_bytes())
    vm.w32(0x80089B00, 0x100)
    vm.w32(0x80089B04, 0x666)
    vm.w32(0x80089B0C, 0x10000)
    for i, (vehicle, other) in enumerate(((FIRST, SECOND), (SECOND, FIRST))):
        bounds = vehicle + BOUNDS
        short_vector(vm, bounds, (-64,) * 3)
        short_vector(vm, bounds + 8, (64,) * 3)
        vm.call(0x8001EA18, bounds)  # buildVehicleBoundsFaces
        for face in range(6):
            vm.w16(vehicle + FACE_CENTERS + 8 * face + 2 * (face % 3), 64 if face < 3 else -64)
        for axis in range(3):
            vm.w16(vehicle + TRANSFORM + 8 * axis, 4096)
        vm.w32(vehicle + TRANSFORM + 20, spacing * i)
        vm.w32(vehicle + CHARACTER, 1)
        # Existing reciprocal records isolate impulse writeback from new-contact damage.
        record = 0x80105000 + 12 * i
        vm.w32(vehicle + HISTORY, record)
        vm.w32(record, other)
        vm.w32(record + 4, 0xDEADBEEF)
        for corner in range(8):
            cp = contact(vehicle, corner)
            for axis, sentinel in enumerate(HELD):
                position = _s16(vm.r16(bounds + 16 + 8 * corner + 2 * axis))
                vm.w16(cp + 12 + 2 * axis, position + (spacing * i if axis == 0 else 0))
                vm.w32(cp + CP_IMPULSE + 4 * axis, sentinel)
            vm.w32(cp + 32 + 4, 4096 if i == 0 else 0)  # tangential Y velocity
    return vm


@unittest.skipUnless(all(p.is_file() for p in IMAGES), "requires Rev 1 and rebuilt images")
class VehiclePairCollisionTests(unittest.TestCase):
    def test_centered_faces_push_apart_and_oppose_slip(self):
        for image in IMAGES:
            with self.subTest(image=image.name):
                vm = pair(image, 96)
                self.assertLess(vm.call(SOLVER, FIRST, SECOND), 0)
                for vehicle, face, sign in ((FIRST, (1, 2, 5, 6), -1), (SECOND, (0, 3, 4, 7), 1)):
                    values = impulses(vm, vehicle)
                    normal, tangent, z = values[face[0]]
                    self.assertGreater(sign * normal, 0)
                    self.assertEqual((tangent, z), (sign * 0x666, 0))
                    self.assertEqual(values, [(normal, tangent, 0) if k in face else (0, 0, 0)
                                              for k in range(8)])

    def test_off_center_face_weights_only_the_normal(self):
        for image in IMAGES:
            with self.subTest(image=image.name):
                vm = pair(image, 96)
                # First car's +X face center lies halfway toward its upper edge.
                vm.w16(FIRST + FACE_CENTERS + 2, 32)
                self.assertLess(vm.call(SOLVER, FIRST, SECOND), 0)
                values = impulses(vm, FIRST)
                self.assertEqual(values[1], (0, -0x666, 0))
                self.assertEqual(values[1], values[2])
                self.assertLess(values[5][0], 0)
                self.assertEqual(values[5][1:], (-0x666, 0))
                self.assertEqual(values[5], values[6])

    def test_individual_corner_and_strict_boundary(self):
        for image in IMAGES:
            for local_x in (-64, -48):
                with self.subTest(image=image.name, local_x=local_x):
                    vm = pair(image, 256)
                    # Seed just corner 7 on or inside the other box's minimum X face.
                    short_vector(vm, contact(FIRST, 7) + 12, (256 + local_x, 0, 0))
                    result = vm.call(SOLVER, SECOND, FIRST)
                    if local_x == -64:
                        self.assertEqual(result, 0)
                        self.assertEqual(impulses(vm, FIRST), [HELD] * 8)
                        self.assertEqual(impulses(vm, SECOND), [HELD] * 8)
                    else:
                        self.assertLess(result, 0)
                        values = impulses(vm, FIRST)
                        self.assertEqual(values[:7], [(0, 0, 0)] * 7)
                        self.assertLess(values[7][0], 0)
                        self.assertEqual(values[7][1:], (-0x666, 0))
                        self.assertEqual(impulses(vm, SECOND), [(0, 0, 0)] * 8)

    def test_last_interior_corner_supplies_the_return_value(self):
        for image in IMAGES:
            for positions, expected in (((-48, -63), -2), ((-63, -48), -16)):
                with self.subTest(image=image.name, positions=positions):
                    vm = pair(image, 256)
                    for corner, x in zip((3, 7), positions):
                        short_vector(vm, contact(FIRST, corner) + 12, (256 + x, 0, 0))
                    self.assertEqual(vm.call(SOLVER, FIRST, SECOND), expected)
                    self.assertLess(impulses(vm, FIRST)[3][0], 0)
                    self.assertLess(impulses(vm, FIRST)[7][0], 0)

    def test_attached_drill_preserves_both_impulse_arrays(self):
        for image in IMAGES:
            with self.subTest(image=image.name):
                vm = pair(image, 96)
                vm.w32(SECOND + CHARACTER, 0)
                vm.w32(SECOND + 0x1128, 1)
                vm.w32(SECOND + 0x112C, FIRST)
                self.assertLess(vm.call(SOLVER, FIRST, SECOND), 0)
                for vehicle in (FIRST, SECOND):
                    self.assertEqual(impulses(vm, vehicle), [HELD] * 8)
                    self.assertNotEqual(vm.r32(vm.r32(vehicle + HISTORY) + 4), 0xDEADBEEF)

    def test_lunge_damage_keeps_both_writes(self):
        for image in IMAGES:
            with self.subTest(image=image.name):
                vm = pair(image, 96)
                vm.call(ADDR_HEAP_INIT, 0x80150000, 0x10000)
                vm.w32(FIRST + CHARACTER, 6)
                vm.w32(FIRST + 0x1120, 1)
                vm.w32(FIRST + 0x628, -16)  # previous Z gives forward travel
                damage = []

                def record_damage(machine):
                    damage.append(tuple(machine.regs[4:7]))
                    return machine.regs[31]

                vm.hooks[0x80023ADC] = record_damage
                for _ in range(2):
                    self.assertLess(vm.call(SOLVER, FIRST, SECOND), 0)
                    self.assertLess(impulses(vm, FIRST)[1][0], 0)
                    self.assertGreater(impulses(vm, SECOND)[0][0], 0)
                self.assertEqual(damage, [(SECOND, FIRST, 600)])
