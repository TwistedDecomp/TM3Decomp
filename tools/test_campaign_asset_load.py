"""Drive all retail world selectors through the real request, CD and preparation code."""

from collections import Counter, defaultdict
import csv
from hashlib import sha256
import struct
import unittest

from retail_campaign_replay import CampaignVM, ROOT
from retail_combat_replay import BATTLE_STATE as BATTLE, _load_asset, _read, _return

RETAIL = ROOT / "SCUS_942.49"
BUILT = ROOT / "build/scus_942.49"
DISC = 0x8007ECFC
CAR_SLOTS = 0x8008A210
BASE = 0x800D8CC8
CHEATS = 0x8007EB88


def load_world(vm, world, cars):
    vm.w32(BATTLE + 0x98, 2 if world == 8 else 0)
    vm.w32(BATTLE + 0xA4, int(world > 8))
    vm.w32(BATTLE + 0x14, world if world < 8 else 0)
    if world > 8:
        vm.w32(CHEATS + (world - 8)*8 + 4, 1)
    vm.w32(BATTLE + 16, len(cars))
    for i, car in enumerate((*cars, 16)):
        vm.w32(BATTLE + 24 + 4*i, car)
    vm.call(0x80048CA4, max_steps=2_000_000)


@unittest.skipUnless(all(p.exists() for p in (RETAIL, BUILT, ROOT / "WORLDS/HOLLYWD.TER")),
                     "requires the local disc files and linked executable")
class CampaignAssetLoadTests(unittest.TestCase):
    def test_base_bank_pitch_lookup_beyond_the_tone_records(self):
        for image in (RETAIL, BUILT):
            for name, programs in (("TM3.VAB", 33), ("TM3LIGHT.VAB", 32)):
                with self.subTest(image=image.name, bank=name):
                    vm = CampaignVM(image.read_bytes())
                    _load_asset(vm, name, BASE, 0x801E0000)
                    self.assertEqual(vm.r16(BASE + 18), programs)
                    length_table = BASE + 32 + 128 * 16 + programs * 512
                    payload = length_table + 512

                    def load_pitches():
                        self.assertEqual(vm.call(0x800409D4, BASE, 0), 34)
                        return [vm.r16(0x800D1E10 + i * 16 + 4) for i in range(34)]

                    original = load_pitches()
                    self.assertEqual(original[programs:], [0x51C] * (34 - programs))
                    self.assertEqual(vm.r8(length_table + 4), 62)
                    vm.w8(length_table + 4, 48)
                    expected = original.copy()
                    expected[programs] = 0x3D5
                    if programs == 32:
                        self.assertEqual(vm.r8(payload + 4), 0)
                        vm.w8(payload + 4, 60)
                        expected[33] = 0x7AA
                    self.assertEqual(load_pitches(), expected)

    def test_menu_world_can_also_be_selected_for_an_elimination_battle(self):
        for image in (RETAIL, BUILT):
            vm = CampaignVM(image.read_bytes())
            vm.w32(BATTLE + 0x98, 0)
            vm.w32(BATTLE + 0xA4, 1)
            vm.w32(BATTLE + 0x14, 3)
            vm.w32(BATTLE + 0x10, 1)
            vm.w32(BATTLE + 0x18, 1)
            vm.w32(BATTLE + 0x1C, 16)
            vm.w32(CHEATS + 4, 1)
            vm.call(0x80048CA4, max_steps=2_000_000)
            self.assertEqual([r.index for r in vm.reads], [3, 37, 60, 71])
            self.assertEqual(vm.r32(CHEATS + 4), 0)
            self.assertEqual(vm.r32(0x80089AE0), vm.r32(0x80089AC8)+0xD8)

    def test_world_placement_records_reach_the_entity_constructor(self):
        with (ROOT / "docs/campaign_pickups.csv").open() as file:
            rows = list(csv.reader(file))[1:]
        for image in (RETAIL, BUILT):
            vm = CampaignVM(image.read_bytes())
            for world, row in enumerate(rows):
                load_world(vm, world, (1, 1))
                cursor = vm.r32(0x80089ADC)
                tile = vm.r32(0x80089AC0)
                end = cursor + vm.r32(tile + 0x2824)
                target = None
                for index in range(128):
                    record = tile + 0x2400 + 8 * index
                    kind = vm.r8(record + 6)
                    if kind == 2:
                        target = (index, _read(vm, record, "<hhh"))
                    if kind in (0, 2):
                        break
                self.assertEqual(target, {5: (0, (7, -4216, -235)),
                                          6: (0, (9372, -2741, -5601))}.get(world))
                kinds, attached = Counter(), Counter()
                placements = 0

                def spawn(m):
                    nonlocal cursor, placements
                    kind, record = m.regs[4:6]
                    self.assertEqual(record, cursor)
                    self.assertEqual(kind, m.r8(record))
                    self.assertNotEqual(kind, 20)  # strips come from weapon handlers
                    if kind == 2:
                        pickup = m.r8(record+12)
                        kinds[pickup] += 1
                        if m.r32(record+16) != 0xFFFFFFFF:
                            attached[pickup] += 1
                    cursor += m.r16(record+10)
                    placements += 1
                    return _return(m, 0)

                vm.hooks[0x8004A38C] = spawn
                vm.call(0x80012E48, max_steps=2_000_000)
                self.assertEqual((world, placements, cursor), (int(row[0]), int(row[1]), end))
                self.assertEqual([kinds[i] for i in range(17)], list(map(int, row[2:19])))
                self.assertEqual(" ".join(f"{k}={n}" for k, n in sorted(attached.items())), row[19])

    def test_ammo_pickup_callbacks_fill_and_clamp_the_selected_slot(self):
        slots = {1: 0, 2: 2, 3: 1, 4: 6, 5: 13, 6: 4, 7: 5, 8: 7, 9: 8,
                 10: 9, 11: 10, 12: 11, 13: 12}
        car, pickup = 0x80140000, 0x80142000
        for image in (RETAIL, BUILT):
            vm = CampaignVM(image.read_bytes())
            vm.w8(car+0xD00, 1)
            for kind, slot in slots.items():
                action = vm.r32(0x8007E070 + 8*kind)
                capacity = vm.r8(0x8007E0F8 + 20*slot + 9)
                vm.w8(pickup, kind)
                vm.w16(pickup+2, 0xFF)
                self.assertEqual(vm.call(action, car, pickup), 1)
                self.assertEqual(vm.r32(car+0xF80), slot)
                self.assertEqual(vm.r16(car+0x1018+16*slot), capacity)
                self.assertEqual(vm.call(action, car, pickup), 0)
                vm.w16(car+0x1018+16*slot, 0)

    def test_all_file_offsets_relocation_and_heap_reuse(self):
        with (ROOT / "docs/campaign_terrain.csv").open() as file:
            terrain = list(csv.DictReader(file))
        with (ROOT / "docs/campaign_assets.csv").open() as file:
            catalog = list(csv.DictReader(file))
        results = []
        for path in (RETAIL, BUILT):
            vm = CampaignVM(path.read_bytes())
            uploads = defaultdict(list)

            def upload(m):
                if m.regs[31] != 0x8004843C:  # LoadImage called by uploadVramImage
                    return
                read = m.reads[-1]
                rect, pixels = m.regs[4:6]
                x, y, width, height = _read(m, rect, "<4H")
                memory, offset = m._buf_off(pixels)
                size = 2*width*height
                payload = sha256(memory[offset:offset+size]).digest()
                uploads[read.index].append((pixels-read.destination, x, y, width, height, payload))

            vm.observers[0x80057AF4] = upload
            for row in catalog:
                ptr = DISC + 8 * int(row["disc_index"])
                self.assertEqual(bytes(vm.r8(ptr+i) for i in range(3)).hex(), row["msf_bcd"])
                self.assertEqual(vm.r32(ptr+4), int(row["bytes"]))
            for world in range(11):
                car = 2*world % 16
                cars = car, car+1, car
                start = len(vm.reads)
                uploads.clear()
                load_world(vm, world, cars)
                reads = vm.reads[start:]
                # The initial load and menu/game bank transitions read a base VAB.
                bank = {0: [3], 8: [4], 9: [3]}.get(world, [])
                expected = bank + [36+car, 37+car, 52+world, 63+world] + ([5] if world == 8 else [])
                self.assertEqual([r.index for r in reads], expected)
                self.assertEqual(vm.r32(0x80089C5C), 2)

                prepared = vm.prepared[-len(reads):]
                cursor = BASE
                for read, (index, address, retained) in zip(reads, prepared):
                    self.assertEqual((index, address), (read.index, read.destination))
                    self.assertEqual(address, cursor)
                    data = (ROOT / read.path).read_bytes()
                    if read.path.endswith((".CAR", ".IMG")):
                        if read.path.endswith(".CAR"):
                            images = [struct.unpack_from("<I", data, 16)[0]]
                        else:
                            first, middle, last = struct.unpack_from("<3I", data)
                            images = [first, last] if middle == last else [first, middle, last]
                        expected_uploads = []
                        for position in images:
                            x, y, w, h = struct.unpack_from("<4H", data, position)
                            if read.path.endswith(".CAR"):
                                x, y = (640, 0) if index == 36+car else (832, 0)
                            pixels = position + 8
                            end = pixels + 2*w*h
                            self.assertLessEqual(end, len(data))
                            expected_uploads.append((pixels, x, y, w, h, sha256(data[pixels:end]).digest()))
                        self.assertEqual(uploads.pop(index), expected_uploads, read.path)
                    if read.path.endswith(".CAR"):
                        offsets = struct.unpack_from("<6I", data)
                        self.assertEqual(retained, offsets[4])
                        slot = index - 36 - car
                        self.assertEqual(vm.r32(CAR_SLOTS + 8*slot), index-36)
                        self.assertEqual(vm.r32(CAR_SLOTS + 8*slot + 4), address)
                        for section in range(4):
                            ptr = vm.call(0x80026C40, index-36, section) & 0xFFFFFFFF
                            self.assertEqual(ptr, address+offsets[section] if offsets[section]!=offsets[section+1] else 0)
                    elif read.path.endswith(".TER"):
                        expected_map = terrain[world]
                        self.assertEqual(read.path, expected_map["path"])
                        self.assertEqual(retained, len(data))
                        tile = vm.r32(0x80089AC0)
                        self.assertEqual(tile-address, struct.unpack_from("<I", data)[0])
                        for off, name, get in ((0x2810, "cells", vm.r16), (0x2812, "faces", vm.r16),
                                               (0x2814, "vertices", vm.r32)):
                            self.assertEqual(get(tile+off), int(expected_map[name]))
                        for ptr, name in ((0x80089AE8, "face_offset"), (0x80089AD8, "vertex_offset")):
                            self.assertEqual(vm.r32(ptr)-address, int(expected_map[name]))
                        # Shipped vehicle and entity placement arrays immediately follow the grid.
                        self.assertEqual(vm.mem[(tile & 0x1FFFFF)+0x2000:(tile & 0x1FFFFF)+0x2800],
                                         data[0x2020:0x2820])
                    else:
                        self.assertEqual(retained, read.size if index == 5 else 0)
                    cursor = (cursor + retained + 3) & ~3
                self.assertEqual(vm.r32(0x80089C60), cursor)
                self.assertEqual(vm.r32(CAR_SLOTS + 16), 0xFFFFFFFF)
                self.assertFalse(uploads)
                if world > 8:
                    self.assertEqual(vm.r32(CHEATS + (world-8)*8 + 4), 0)
            results.append((vm.reads, vm.prepared))
        self.assertEqual(*results)
