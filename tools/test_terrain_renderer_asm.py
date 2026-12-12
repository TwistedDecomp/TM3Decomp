"""Verification tests for the mixed-source terrain renderer (0x80010B1C-0x800115C4).

Entry points executed:
  - Assembled build/scus_942.49 vs unmodified retail SCUS_942.49 for
    func_80010B1C (2,728 B).

Callees verified & executed:
  - gteNormalizeVec16To16 (0x8001E470, from src/norm_short_short.c)
  - func_800115C4 (0x800115C4, 1,944 B, kept linked from src/gouraud_map_quad_subdivide.c)
  - func_80011D5C (0x80011D5C, 1,480 B, kept linked from src/flat_map_quad_subdivide.c)
  - Synthetic entity draw callbacks (verified invoked on passes 0, 1, 3 and skipped on pass 2).

Comparison basis:
  - Exact 2,728 B retail span, ELF symbol offset/size, single linker-map owner,
    confirmation that adjacent Gouraud/flat subdivision routines remain linked from
    their existing C+GTE objects, and differential execution of built vs retail
    covering camera-yaw sector lookup, pass-2 entity callback skip, direct POLY_GT4/
    POLY_FT4/POLY_GT3/POLY_FT3 emission, offscreen/disabled/backface/z<=0 rejection,
    and close-quad subdivision dispatch into func_800115C4 and func_80011D5C.
"""

import math
import re
import struct
import subprocess
import unittest

from test_gte_scale_boundaries import (
    ROM_BASE,
    ROM_PATH,
    ROOT,
    _s16,
    _s32,
    _u32,
)
from test_vehicle_render_prototypes_asm import ScratchpadGteVM
from test_rendered_combat import compile_terrain_draft
from audit_reference import oracle
from retail_campaign_replay import CampaignVM
from terrain_materials import TOURNAMENT, materials, retail_asset
from test_campaign_asset_load import load_world

BUILT_BIN = ROOT / "build" / "scus_942.49"
BUILT_MAP = ROOT / "build" / "scus_942.49.map"
BUILT_OBJ = ROOT / "build" / "src" / "draw_visible_terrain_tiles.o"

ADDR_TERRAIN_RENDERER = 0x80010B1C
SIZE_TERRAIN_RENDERER = 0xAA8
ADDR_GOURAUD_SUBDIV = 0x800115C4
ADDR_FLAT_SUBDIV = 0x80011D5C
ADDR_TILE_MAP_PTR = 0x80089AC0
ADDR_VERTICES_PTR = 0x80089AD8
ADDR_PACKETS_PTR = 0x80089AE8
ADDR_SCREEN_X_LIMIT = 0x80089C28

# Synthetic RAM layout shared by the fixture and its packet observers.
TEST_PACKET_BUFFER = 0x80124000
TEST_FACE_RECORDS = 0x80143400


class PacketTraceVM(ScratchpadGteVM):
    def __init__(self, image, packet, packet_size):
        super().__init__(image)
        self.events = []
        self.packet = packet
        self.packet_end = packet + packet_size

    def exec_insn(self, insn, pc):
        if ADDR_TERRAIN_RENDERER <= pc < ADDR_GOURAUD_SUBDIV:
            if insn == 0x4B400006:
                self.events.append("nclip")
            elif insn >> 26 == 0x3A:  # swc2 to the current packet
                addr = self.regs[(insn >> 21) & 31] + _s16(insn)
                if self.packet <= addr < self.packet_end:
                    self.events.append(((insn >> 16) & 31, addr - self.packet))
        return super().exec_insn(insn, pc)


@unittest.skipUnless(ROM_PATH.exists() and BUILT_BIN.exists(), "Retail or built binary missing")
class TerrainRendererAsmTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.retail = ROM_PATH.read_bytes()
        cls.built = BUILT_BIN.read_bytes()

    def test_exact_retail_span_symbol_and_adjacent_c_gte_subdivision_owners(self):
        off = (ADDR_TERRAIN_RENDERER - 0x80010000) + ROM_BASE
        self.assertEqual(
            self.built[off : off + SIZE_TERRAIN_RENDERER],
            self.retail[off : off + SIZE_TERRAIN_RENDERER],
        )

        nm_out = subprocess.check_output(
            ["mipsel-linux-gnu-nm", "-S", str(BUILT_OBJ)], text=True
        )
        syms = {}
        for line in nm_out.splitlines():
            m = re.match(r"^([0-9a-f]+)\s+([0-9a-f]+)\s+T\s+(\w+)$", line)
            if m:
                syms[m.group(3)] = (int(m.group(1), 16), int(m.group(2), 16))
        self.assertEqual(syms, {"drawVisibleTerrainTiles": (0, SIZE_TERRAIN_RENDERER)})

        link_map = BUILT_MAP.read_text()
        self.assertRegex(
            link_map,
            r"\.text\s+0x80010b1c\s+0xaa8\s+build/src/draw_visible_terrain_tiles\.o",
        )
        # Verify adjacent Gouraud and flat subdivision routines remain linked from C+GTE sources
        self.assertRegex(
            link_map,
            r"\.text\s+0x800115c4\s+0x798\s+build/src/gouraud_map_quad_subdivide\.o",
        )
        self.assertRegex(
            link_map,
            r"\.text\s+0x80011d5c\s+0x5c8\s+build/src/flat_map_quad_subdivide\.o",
        )

    def test_all_sector_records_and_yaw_samples(self):
        yaw = self.built[0x57D14:0x57F15]
        expected = [round(math.acos(z / 256) * 128 / math.pi) for z in range(-256, 257)]
        self.assertEqual(list(yaw), expected)
        self.assertEqual(self.built[0x57F15:0x57F18], bytes(3))
        self.assertEqual(self.built[0x57D14:0x6C118], self.retail[0x57D14:0x6C118])
        for sector in range(64):
            with self.subTest(sector=sector):
                begin = 0x57F18 + sector * 1288
                coords = list(struct.iter_unpack("bb", self.built[begin:begin + 1280]))
                near, middle, far, reserved = struct.unpack_from("<4h", self.built, begin + 1280)
                offsets = [(packed // 2, z) for packed, z in coords]
                distances = [x * x + z * z for x, z in offsets]
                self.assertEqual(len(set(offsets)), 640)
                self.assertEqual(distances, sorted(distances))
                self.assertEqual((near, middle, far, reserved), (
                    sum(d < 32 for d in distances), sum(32 <= d < 49 for d in distances),
                    sum(d >= 49 for d in distances), 0,
                ))
                self.assertEqual([packed & 1 for packed, _ in coords],
                                 [int(16 <= d < 49 or d >= 100) for d in distances])

    def test_camera_sector_and_four_pass_tile_traversal(self):
        vm = ScratchpadGteVM(self.built)
        grid, view, header, draw = 0x80140000, 0x80122000, 0x80123000, 0x80123800
        # All grid words select tile zero. It has two empty groups and one drawable.
        tile = grid + 0x283C
        vm.w32(ADDR_TILE_MAP_PTR, grid)
        vm.w32(tile + 0x0C, header)
        vm.w32(header + 0x2C, draw)
        vm.w32(0x801F0010, 100)
        vm.w32(0x801F0014, view)
        visits, groups, draws = [], [], []
        read_half, read_byte = vm.r16, vm.r8

        def observe_grid(addr):
            if grid <= addr < grid + 8192:
                visits.append((vm.regs[16], (addr - grid) // 2, vm.regs[18]))
            return read_half(addr)

        def observe_group(addr):
            if addr in (tile + 0x29, tile + 0x31):
                groups.append((vm.regs[16], (addr - tile - 0x29) // 8))
            return read_byte(addr)

        def on_draw(state):
            draws.append(visits[-1])
            return state.regs[31]

        vm.r16, vm.r8 = observe_grid, observe_group
        vm.hooks[draw] = on_draw
        # The last case moves the camera to the edge to exercise signed offsets and clipping.
        for sector, center in [(s, 32) for s in range(64)] + [(63, 0)]:
            with self.subTest(sector=sector, center=center):
                angle = sector * math.tau / 64
                vm.w16(view + 0x48, round(-4096 * math.sin(angle)))
                vm.w16(view + 0x4C, round(4096 * math.cos(angle)))
                for offset in (0x30, 0x38):
                    vm.w32(view + offset, (center - 32) * 1024)
                visits.clear()
                groups.clear()
                draws.clear()
                self.assertEqual(vm.call(ADDR_TERRAIN_RENDERER, 0, 0, 1, 0), 100)
                begin = 0x57F18 + sector * 1288
                offsets = list(struct.iter_unpack("bb", self.retail[begin:begin + 1280]))
                near, middle, far = struct.unpack_from("<3h", self.retail, begin + 1280)
                mid = offsets[near:near + middle]
                passes = [offsets[:near], mid, mid, offsets[near + middle:near + middle + far]]
                expected = []
                for pass_index, band in enumerate(passes):
                    for packed, dz in band:
                        x, z = center + packed // 2, center + dz
                        if 0 <= x < 64 and 0 <= z < 64:
                            expected.append((pass_index, 64 * z + x, 12 * (packed & 1)))
                self.assertEqual(visits, expected)
                self.assertEqual(groups, [(i, i // 2) for i, _, _ in expected])
                self.assertEqual(draws, [visit for visit in expected if visit[0] != 2])

    def _run_synthetic_terrain(self, vm, *, with_callbacks, cam_z, vertex_count=4,
                               faces=None, packet_room=0x4000, face_budget=100):
        map_addr = 0x80140000
        ot_addr = 0x80120000
        buckets = 1024
        pkt_addr = TEST_PACKET_BUFFER
        pkt_size = 0x4000
        pkt_limit = pkt_addr + packet_room
        view_addr = 0x80122000
        verts_addr = map_addr + 0x3000
        recs_addr = TEST_FACE_RECORDS
        tex_addr = map_addr + 0x3800
        ent_addr = 0x80123000
        cb_stub = 0x80123800

        # Populate 64x64 grid with 0xFFFF except tile (32, 32) -> 0
        for i in range(64 * 64):
            vm.w16(map_addr + i * 2, 0xFFFF)
        vm.w16(map_addr + (32 * 64 + 32) * 2, 0)
        tile_addr = map_addr + 0x283C

        # Optional entity callback on tile 0: advances *cursor by 4 B and records call
        cb_calls = []
        if with_callbacks:
            vm.w32(tile_addr + 0x0C, ent_addr)  # tile->drawHead
            vm.w32(ent_addr + 0x0C, 0)          # entity->drawNext = NULL
            vm.w32(ent_addr + 0x2C, cb_stub)    # entity->draw

            def entity_cb(m):
                a0, a1, a2, a3 = m.regs[4], m.regs[5], m.regs[6], m.regs[7]
                cur = m.r32(a2)
                cb_calls.append((a0, a1, cur, a3))
                m.w32(cur, 0xCAFE0000 | len(cb_calls))
                m.w32(a2, cur + 4)
                return m.regs[31]

            vm.hooks[cb_stub] = entity_cb

        # Write two QuadTexture entries (textureIndex 0 and 1, 12 B each)
        tex0 = struct.pack("<BBHBBHBBBB", 0, 0, 0x1234, 64, 0, 0x5678, 0, 64, 64, 64)
        tex1 = struct.pack("<BBHBBHBBBB", 16, 16, 0x2345, 80, 16, 0x6789, 16, 80, 80, 80)
        for i, b in enumerate(tex0 + tex1):
            vm.w8(tex_addr + i, b)

        # The first four form a quad. Extra vertices exercise padded projection batches.
        verts = ((-40, -40, 0), (40, -40, 0), (-40, 40, 0), (40, 40, 0),
                 (-2000, 0, 10), (2000, 0, 20), (10, 0, 30), (3000, 0, 40), (-3000, 0, 50))
        for i, (vx, vy, vz) in enumerate(verts):
            vm.w16(verts_addr + 8 * i + 0, vx)
            vm.w16(verts_addr + 8 * i + 2, vy)
            vm.w16(verts_addr + 8 * i + 4, vz)
            vm.w16(verts_addr + 8 * i + 6, 0)

        recs = bytearray()
        def add_gouraud(code, v, en, ds, bias=2):
            r = bytearray(24)
            struct.pack_into("<BBBBbbbb", r, 0, 0x80, 0x70, 0x60, code, v[0], v[1], v[2], v[3])
            struct.pack_into("<BBBB", r, 8, 0x50, 0x60, 0x70, bias)
            struct.pack_into("<BBBB", r, 12, 0x40, 0x50, 0x60, ds)
            struct.pack_into("<BBBB", r, 16, 0x30, 0x40, 0x50, en)
            struct.pack_into("<I", r, 20, tex_addr)
            recs.extend(r)

        def add_flat(code, v, en, ds, bias=1):
            r = bytearray(16)
            struct.pack_into("<BBBBbbbb", r, 0, 0x90, 0x80, 0x70, code, v[0], v[1], v[2], v[3])
            struct.pack_into("<BBBB", r, 8, bias, ds, en, 0)
            struct.pack_into("<I", r, 12, tex_addr)
            recs.extend(r)

        packet_offset = 0
        if faces is None:
            faces = (
                (0x3C, (0, 1, 2, 3), 1, 0),
                (0x2C, (0, 1, 2, 3), 1, 0),
                (0x34, (0, 1, 2, 0), 1, 0),
                (0x24, (0, 1, 2, 0), 1, 0),
                (0x3C, (0, 1, 2, 3), 0, 0),  # disabled
                (0x24, (0, 2, 1, 0), 1, 0),  # back-facing
            )
            if vertex_count == 3:
                packet_offset = 40  # skip the two quads for a single projection batch
        for code, indices, enabled, double_sided in faces:
            add_face = add_gouraud if code in (0x3C, 0x34) else add_flat
            add_face(code, indices, enabled, double_sided)

        for i, b in enumerate(recs):
            vm.w8(recs_addr + i, b)

        vm.w8(tile_addr + 0x28, vertex_count)
        vm.w8(tile_addr + 0x29, 1 if packet_offset else len(faces))
        vm.w16(tile_addr + 0x2A, 0)
        vm.w32(tile_addr + 0x2C, packet_offset)

        # Globals read by func_80010B1C
        vm.w32(ADDR_TILE_MAP_PTR, map_addr)
        vm.w32(ADDR_VERTICES_PTR, verts_addr)
        vm.w32(ADDR_PACKETS_PTR, recs_addr)
        vm.w16(ADDR_SCREEN_X_LIMIT, 320)

        # Identity camera at (0, 0, cam_z) looking along +Z
        vm.gte_ctrl[0] = 4096
        vm.gte_ctrl[1] = 0
        vm.gte_ctrl[2] = 4096
        vm.gte_ctrl[3] = 0
        vm.gte_ctrl[4] = 4096
        vm.gte_ctrl[5] = 0
        vm.gte_ctrl[6] = 0
        vm.gte_ctrl[7] = _u32(-cam_z)

        # PlayerView: position=(0,0,0) -> center tile (32,32); view.m[6]=0, view.m[8]=4096
        vm.w32(view_addr + 0x30, 0)
        vm.w32(view_addr + 0x38, 0)
        vm.w16(view_addr + 0x48, 0)
        vm.w16(view_addr + 0x4C, 4096)

        for b in range(buckets):
            vm.w32(ot_addr + 4 * b, 0x00FFFFFF)

        # Track whether subdivision callees func_800115C4 / func_80011D5C are reached
        subdiv_calls = {"gouraud": 0, "flat": 0}
        orig_exec = vm.exec_insn

        def tracking_call():
            # Pass the face budget and view as stack arguments.
            vm.regs[29] = 0x801F0000
            vm.w32(0x801F0010, face_budget)
            vm.w32(0x801F0014, view_addr)
            vm.regs[4], vm.regs[5], vm.regs[6], vm.regs[7] = ot_addr, pkt_addr, buckets, pkt_limit
            vm.regs[28] = 0x800894C0
            vm.regs[31] = 0x80000000
            pc = ADDR_TERRAIN_RENDERER
            for _ in range(200000):
                if pc == 0x80000000:
                    return _s32(vm.regs[2])
                if pc == ADDR_GOURAUD_SUBDIV:
                    subdiv_calls["gouraud"] += 1
                elif pc == ADDR_FLAT_SUBDIV:
                    subdiv_calls["flat"] += 1
                if pc in vm.hooks:
                    pc = vm.hooks[pc](vm)
                    continue
                insn = vm.r32(pc)
                nxt = orig_exec(insn, pc)
                if nxt is not None:
                    orig_exec(vm.r32(pc + 4), pc + 4)
                    pc = nxt
                else:
                    pc = _u32(pc + 4)
            raise RuntimeError(f"Execution limit exceeded at {pc:#x}")

        ret = tracking_call()
        ot_bytes = bytes(vm.mem[(ot_addr & 0x1FFFFFFF) : (ot_addr & 0x1FFFFFFF) + buckets * 4])
        pkt_bytes = bytes(vm.mem[(pkt_addr & 0x1FFFFFFF) : (pkt_addr & 0x1FFFFFFF) + pkt_size])
        return ret, ot_bytes, pkt_bytes, bytes(vm.spad), list(vm.gte), cb_calls, subdiv_calls, list(vm.gte_ctrl)

    def _terrain_draft_image(self):
        if not (oracle.compiler_path("4.4").exists() and (ROOT / "build/scus_942.49.elf").exists()):
            self.skipTest("requires reference compiler and ELF")
        draft = compile_terrain_draft(self.retail, ADDR_TERRAIN_RENDERER)
        self.assertLessEqual(len(draft), SIZE_TERRAIN_RENDERER)
        image = bytearray(self.retail)
        offset = ROM_BASE + ADDR_TERRAIN_RENDERER - 0x80010000
        image[offset:offset + len(draft)] = draft
        return image

    def test_pass_counts_sampled_before_first_tile(self):
        sector = 0x80067718
        grid = 0x80140000
        for label, image in (("retail", self.retail), ("draft", self._terrain_draft_image())):
            with self.subTest(image=label):
                vm = ScratchpadGteVM(image)
                counts, visits = [], []
                read_half = vm.r16

                def observe(address):
                    if sector + 0x500 <= address <= sector + 0x504:
                        counts.append((address - sector, len(visits)))
                    if grid <= address < grid + 8192:
                        visits.append((address - grid) // 2)
                    return read_half(address)

                vm.r16 = observe
                self._run_synthetic_terrain(vm, with_callbacks=True, cam_z=-2000)
                self.assertEqual(set(counts), {(0x500, 0), (0x502, 0), (0x504, 0)})
                offsets = list(struct.iter_unpack("bb", self.retail[0x57F18:0x58418]))
                expected = offsets[:35] + offsets[35:48] * 2 + offsets[48:]
                self.assertEqual(visits, [(32 + dz) * 64 + 32 + (x >> 1) for x, dz in expected])

    def test_draft_projection_batches(self):
        image = self._terrain_draft_image()
        class ProjectionVM(ScratchpadGteVM):
            def exec_insn(self, insn, pc):
                if ADDR_TERRAIN_RENDERER <= pc < ADDR_GOURAUD_SUBDIV:
                    if insn == 0x4A280030:
                        self.events.append("rtpt")
                    elif insn >> 26 == 0x3A:  # swc2, first register of each triple store
                        reg = (insn >> 16) & 31
                        addr = self.regs[(insn >> 21) & 31] + _s16(insn)
                        if 0x1F800000 <= addr < 0x1F800260 and reg in (12, 17):
                            self.events.append("screen" if reg == 12 else "depth")
                return super().exec_insn(insn, pc)

            def w8(self, addr, value):
                if 0x1F800260 <= addr < 0x1F800260 + 76:
                    self.events.append(addr - 0x1F800260)
                super().w8(addr, value)

        for count in (3, 4, 6, 7, 9):
            with self.subTest(vertices=count):
                runs = []
                expected = ["rtpt", "screen", "depth"]
                for first in range(0, count, 3):
                    if first + 3 < count:
                        expected.append("rtpt")
                    expected.extend(range(first, first + 3))
                    if first + 3 < count:
                        expected.extend(("screen", "depth"))
                for executable in (self.retail, image):
                    vm = ProjectionVM(executable)
                    vm.events = []
                    runs.append(self._run_synthetic_terrain(vm, with_callbacks=False, cam_z=-2000,
                                                            vertex_count=count))
                    self.assertEqual(vm.events, expected)
                self.assertEqual(*runs)

    @unittest.skipUnless(all((ROOT / f"WORLDS/{name}.TER").is_file()
                             for name in (*TOURNAMENT, "MENU", "CKSHOUSE", "WAREHOUS")),
                         "requires local disc terrain assets")
    def test_shipped_vertex_group_extents(self):
        groups = partial = max_vertices = 0
        pool_crossings = {}
        for name in (*TOURNAMENT, "MENU", "CKSHOUSE", "WAREHOUS"):
            data = retail_asset(f"WORLDS/{name}.TER")
            tile, = struct.unpack_from("<I", data)
            tiles, _, vertices = struct.unpack_from("<HHI", data, tile + 0x2810)
            rows = list(materials(name))
            stream = int(rows[0]["file_offset"], 16) + 32 * len(rows)
            crossings = []
            for index in range(tiles):
                for group in (0, 1):
                    header = tile + 0x283c + 56 * index + 40 + 8 * group
                    count, faces, first, offset = struct.unpack_from("<BBHI", data, header)
                    if not faces:
                        continue
                    groups += 1
                    max_vertices = max(max_vertices, count)
                    partial += count % 3 != 0
                    self.assertLessEqual(first + count, vertices)
                    projected = (count + 2) // 3 * 3
                    if first + projected > vertices:
                        crossings.append(first + projected - vertices)
                    face = stream + offset
                    for _ in range(faces):
                        code = data[face + 3]
                        corners = 4 if code & 8 else 3
                        self.assertLess(max(data[face+4:face+4+corners]), count)
                        face += 24 if code & 16 else 16
            if crossings:
                # With no trailing Gouraud primitives, the four-byte trailer follows the pool.
                self.assertEqual(struct.unpack_from("<I", data, tile + 0x2838)[0], 0)
                pool_crossings[name] = crossings
        self.assertEqual((groups, partial, max_vertices), (11391, 6228, 64))
        self.assertEqual(pool_crossings, {"HOLLYWD": [2], "HANGAR18": [2], "NPOLE": [2],
                                          "TOKYO": [2], "BLIMP": [2, 2], "MENU": [2, 2],
                                          "CKSHOUSE": [2, 2], "WAREHOUS": [2, 2]})

    @unittest.skipUnless((ROOT / "WORLDS/NPOLE.TER").is_file(), "requires North Pole terrain")
    def test_north_pole_final_vertex_batch(self):
        data = retail_asset("WORLDS/NPOLE.TER")
        _, tile_end = struct.unpack_from("<II", data)

        def draw(image, replace_tail):
            vm = CampaignVM(image)
            load_world(vm, TOURNAMENT.index("NPOLE"), [0])
            grid = vm.r32(ADDR_TILE_MAP_PTR)
            tile = grid + 0x283c + 661 * 56
            end = vm.r32(ADDR_VERTICES_PTR) + 8 * vm.r32(grid + 0x2814)
            self.assertEqual(bytes(vm.r8(end+i) for i in range(16)), data[tile_end-4:tile_end+12])
            # Isolate tile 661 in the far pass, which selects its second packet group.
            for i in range(4096):
                vm.w16(grid + 2*i, 0xffff)
            dx, dz = struct.unpack_from("<bb", self.retail, 0x57f18 + 2*48)
            vm.w16(grid + 2*(32 + dx//2 + (32 + dz)*64), 661)
            vm.w32(tile + 12, 0)
            view, table, packet = 0x801ce000, 0x801c0000, 0x801c1800
            vm.w32(view + 0x30, 0)
            vm.w32(view + 0x38, 0)
            vm.w16(view + 0x48, 0)
            vm.w16(view + 0x4c, 4096)
            for i in range(1024):
                vm.w32(table + 4*i, 0xffffff)
            vm.w16(ADDR_SCREEN_X_LIMIT, 320)
            vm.gte_ctrl[0:8] = [0xf000, 0, 4096, 0, 0xf000, 20500, 3000, 14000]
            vm.gte_ctrl[24:27] = [160 << 16, 120 << 16, 240]
            if replace_tail:
                for i in range(16):
                    vm.w8(end+i, 0x42)

            reads, read_word = [], vm.r32
            def observe(address):
                if end - 32 <= address < end + 16:
                    reads.append(address - end)
                return read_word(address)
            vm.r32 = observe
            vm.w32(0x801f0010, 100)
            vm.w32(0x801f0014, view)
            self.assertEqual(vm.call(ADDR_TERRAIN_RENDERER, table, packet, 1024, packet + 4096), 99)
            self.assertEqual(reads, list(range(-32, 16, 4)))
            order = tuple(vm.r32(table + 4*i) for i in range(1024))
            self.assertEqual(order.count(packet & 0xffffff), 1)
            command = bytes(vm.r8(packet+i) for i in range(52))
            self.assertEqual(command[7], 0x3c)
            screen = tuple(vm.r32(0x1f800000 + 4*i) for i in range(6))
            return order, command, screen[:4], screen[4:]

        results = []
        for image in (self.retail, self._terrain_draft_image()):
            original, changed = draw(image, False), draw(image, True)
            self.assertEqual(original[:3], changed[:3])
            self.assertNotEqual(original[3], changed[3])
            results.append((original, changed))
        self.assertEqual(*results)

    def test_draft_gouraud_quad_packet(self):
        self._check_draft_quad_packet(0x3C, "gouraud", 368, (8, 20, 32, 44), 52)

    def test_draft_flat_quad_packet(self):
        self._check_draft_quad_packet(0x2C, "flat", 288, (8, 16, 24, 32), 40)

    def _check_draft_quad_packet(self, code, kind, cutoff, xy, packet_size):
        image = self._terrain_draft_image()
        packet = TEST_PACKET_BUFFER

        front = ((0, 1, 2, 3), 1, 0)
        reverse = (0, 2, 1, 3)
        prepared = ["nclip", (12, xy[0]), (13, xy[1]), (14, xy[2]), "nclip"]
        direct = prepared + [(12, xy[3])]
        # Depth is camera distance / 4. Subdivision requires depth < 320 and room strictly above the packet-specific cutoff.
        cases = (
            (-1279, cutoff + 1, front, 1, 99, prepared),
            (-1280, cutoff + 1, front, 0, 99, direct),
            (-1279, cutoff, front, 0, 99, direct),
            (-1279, cutoff - 1, front, 0, 99, direct),
            (-1280, cutoff + 1, (reverse, 1, 0), 0, 100, prepared),
            (-1280, cutoff + 1, (reverse, 1, 1), 0, 99, direct),
            (-1280, cutoff + 1, ((0, 1, 2, 3), 0, 0), 0, 100, ["nclip"]),
            (-600, cutoff + 1, ((4, 5, 4, 5), 1, 0), 0, 100, []),
            (0, cutoff + 1, front, 0, 100, prepared),
        )
        for cam_z, room, face, calls, budget, expected in cases:
            with self.subTest(cam_z=cam_z, room=room, face=face):
                runs = []
                for executable in (self.retail, image):
                    vm = PacketTraceVM(executable, packet, packet_size)
                    for offset in range(0, packet_size, 4):
                        vm.w32(packet + offset, 0xA5A5A5A5)
                    result = self._run_synthetic_terrain(vm, cam_z=cam_z, with_callbacks=False,
                                                         vertex_count=6, faces=[(code, *face)],
                                                         packet_room=room)
                    self.assertEqual(vm.events, expected)
                    self.assertEqual(result[0], budget)
                    expected_calls = {"gouraud": 0, "flat": 0}
                    expected_calls[kind] = calls
                    self.assertEqual(result[6], expected_calls)
                    if expected == direct:
                        self.assertEqual(vm.r8(packet + 3), packet_size // 4 - 1)
                        self.assertEqual(vm.r8(packet + 7), code)
                        for offset in xy[2:]:
                            self.assertEqual(vm.r16(packet + offset + 6), 0xA5A5)
                    runs.append(result)
                self.assertEqual(*runs)

    def test_draft_textured_triangle_packets(self):
        image = self._terrain_draft_image()
        packet = TEST_PACKET_BUFFER
        front = (0, 1, 2, 5)
        reverse = (0, 2, 1, 5)
        # The fourth index is unused, including during horizontal clipping.
        for code, xy, size in ((0x34, (8, 20, 32), 40), (0x24, (8, 16, 24), 32)):
            prepared = ["nclip", *zip((12, 13, 14), xy)]
            cases = (
                (-1280, front, 1, 0, prepared, True),
                (-1280, reverse, 1, 0, prepared, False),
                (-1280, reverse, 1, 1, prepared, True),
                (0, front, 1, 1, prepared, False),
                (-1280, front, 0, 0, ["nclip"], False),
                (-600, (4, 5, 4, 0), 1, 1, [], False),
            )
            for cam_z, indices, enabled, double_sided, events, accepted in cases:
                with self.subTest(code=code, depth=-cam_z, indices=indices, enabled=enabled,
                                  double_sided=double_sided):
                    runs = []
                    for executable in (self.retail, image):
                        vm = PacketTraceVM(executable, packet, size)
                        for offset in range(0, size + 4, 4):
                            vm.w32(packet + offset, 0xA5A5A5A5)
                        result = self._run_synthetic_terrain(
                            vm, cam_z=cam_z, with_callbacks=False, vertex_count=6,
                            faces=[(code, indices, enabled, double_sided)])
                        self.assertEqual(vm.events, events)
                        self.assertEqual(result[0], 99 if accepted else 100)
                        self.assertEqual(vm.r32(packet + size), 0xA5A5A5A5)
                        if events == prepared:
                            self.assertEqual(vm.r32(packet + xy[0] + 4), 0x12340000)
                            self.assertEqual(vm.r32(packet + xy[1] + 4), 0x56780040)
                            self.assertEqual(vm.r16(packet + xy[2] + 4), 0x4000)
                            self.assertEqual(vm.r16(packet + xy[2] + 6), 0xA5A5)
                        else:
                            self.assertEqual(result[2][:size], bytes([0xA5]) * size)
                        if accepted:
                            self.assertEqual(vm.r8(packet + 3), size // 4 - 1)
                            self.assertEqual(vm.r8(packet + 7), code)
                        else:
                            self.assertEqual(result[2][:8], bytes([0xA5]) * 8)
                        runs.append(result)
                    self.assertEqual(*runs)

    def _check_face_budget(self, draft, faces, budget, room, visited, remaining, packets, subdivisions):
        # The two faces have different commands. Observe their command-byte reads
        # to distinguish rejection, which still visits a record, from early exit.
        first_code, second_code = faces[0][0], faces[1][0]
        command_addr = TEST_FACE_RECORDS + 3
        second_addr = command_addr + (24 if first_code in (0x3C, 0x34) else 16)
        packet = TEST_PACKET_BUFFER
        runs = []
        for image in (self.retail, draft):
            vm = ScratchpadGteVM(image)
            seen = []
            read_byte = vm.r8

            def observe_command(addr):
                value = read_byte(addr)
                if addr in (command_addr, second_addr):
                    seen.append(value)
                return value

            vm.r8 = observe_command
            start = packet & 0x1FFFFF
            vm.mem[start:start + 0x4000] = b"\xa5" * 0x4000
            result = self._run_synthetic_terrain(vm, cam_z=-600, with_callbacks=False,
                                                 faces=faces, packet_room=room, face_budget=budget)
            self.assertEqual(seen, [first_code, second_code][:visited])
            self.assertEqual(result[0], remaining)
            self.assertEqual(result[6], subdivisions)
            # Check each DMA tag's length and previous link, then every OT head.
            heads = [0xFFFFFF] * 1024
            offset = 0
            for code, bucket in packets:
                size = {0x24: 32, 0x34: 40, 0x2C: 40, 0x3C: 52}[code]
                self.assertEqual(vm.r8(packet + offset + 7), code)
                self.assertEqual(vm.r32(packet + offset), ((size // 4 - 1) << 24) | heads[bucket])
                heads[bucket] = (packet + offset) & 0xFFFFFF
                offset += size
            self.assertEqual(result[1], struct.pack("<1024I", *heads))
            # A rejected FT3 still prepares the first 32 bytes at the cursor.
            end = max(offset, 32 if visited and first_code == 0x24 else 0)
            self.assertLessEqual(end, room)
            self.assertEqual(result[2][end:], b"\xa5" * (len(result[2]) - end))
            runs.append(result)
        self.assertEqual(*runs)

    def test_rejected_triangle_with_limited_budget_and_packet_room(self):
        draft = self._terrain_draft_image()
        faces = [(0x24, (0, 2, 1, 0), 1, 0), (0x34, (0, 1, 2, 0), 1, 0)]
        for budget in (0, 1, 2):
            for room in (63, 64, 65, 127, 128, 129):
                with self.subTest(budget=budget, room=room):
                    visited = min(budget, room // 64)
                    packets = [(0x34, 152)] if visited == 2 else []
                    self._check_face_budget(draft, faces, budget, room, visited,
                                            budget - len(packets), packets, {"gouraud": 0, "flat": 0})

    def test_packet_room_after_subdivision(self):
        draft = self._terrain_draft_image()
        for quad, triangle, size, bucket in ((0x2C, 0x24, 288, 151), (0x3C, 0x34, 368, 152)):
            faces = [(quad, (0, 1, 2, 3), 1, 0), (0x34, (0, 1, 2, 0), 1, 0)]
            children = [(quad, bucket)] * 4 + [(triangle, bucket)] * 4
            for spare in (63, 64, 65, 127, 128, 129):
                with self.subTest(quad=quad, spare=spare):
                    # Retail clamps the count before decrementing for the current
                    # quad. Even 127 spare bytes cannot admit the next record.
                    follow = spare >= 128
                    packets = children + ([(0x34, 152)] if follow else [])
                    self._check_face_budget(draft, faces, 2, size + spare,
                                            2 if follow else 1, 0 if follow else 1, packets,
                                            {"gouraud": int(quad == 0x3C), "flat": int(quad == 0x2C)})

    def test_direct_emission_subdivision_dispatch_and_entity_callbacks(self):
        # Far camera (cam_z = -2000 -> z = 500 >= 320): direct GT4/FT4/GT3/FT3 emission + callbacks
        b_far = self._run_synthetic_terrain(ScratchpadGteVM(self.built), with_callbacks=True, cam_z=-2000)
        r_far = self._run_synthetic_terrain(ScratchpadGteVM(self.retail), with_callbacks=True, cam_z=-2000)
        self.assertEqual(b_far, r_far)
        self.assertEqual(b_far[0], 96)  # 4 of 6 faces accepted (disabled & back-facing rejected)
        self.assertEqual(b_far[6], {"gouraud": 0, "flat": 0})
        self.assertGreater(len(b_far[5]), 0)  # entity callback fired

        # Close camera (cam_z = -600 -> z = 150 < 320): triggers BOTH func_800115C4 & func_80011D5C!
        b_near = self._run_synthetic_terrain(ScratchpadGteVM(self.built), with_callbacks=False, cam_z=-600)
        r_near = self._run_synthetic_terrain(ScratchpadGteVM(self.retail), with_callbacks=False, cam_z=-600)
        self.assertEqual(b_near, r_near)
        self.assertEqual(b_near[0], 96)
        self.assertEqual(b_near[6], {"gouraud": 1, "flat": 1})


if __name__ == "__main__":
    unittest.main()
