"""Verification tests for the three mixed-source vehicle prototypes (0x80010000-0x80010B1C).

Entry points executed:
  - Assembled build/scus_942.49 vs unmodified retail SCUS_942.49
    across all 3 vehicle-rendering prototypes (no references found in the
    checked retail executable):
    * func_80010000 (0x80010000, 932 B; 40*n budget, unclamped shade)
    * func_800103A4 (0x800103A4, 960 B; 76*n+12 budget, min(shade, 0x7F))
    * func_80010764 (0x80010764, 952 B; 36*n+12 budget, min(shade, 0x7F))

Callees hooked:
  - None (all 3 are leaf MIPS-I + GTE routines).

Comparison basis:
  - Exact byte spans, ELF symbol offsets/sizes, single linker-map owner,
    and focused differential execution cases distinguishing the three variants:
    * Packet-buffer room limits (40*n vs 76*n+12 vs 36*n+12) and the mismatch
      between space reserved and POLY_FT3/POLY_FT4 packets actually emitted
      (func_80010764 overruns limit on 4 quads; func_800103A4 emits only FT4).
    * Shade clamping (func_80010000 unclamped 0xC0 vs func_800103A4/0x80010764
      clamped 0x7F, plus dead vehicle->special bit).
    * Scratchpad matrix selector fallthrough (kind < 0 -> 0x1F800078 vs all
      kind >= 0 falling through to 0x1F800096) and unaligned 30 B / 0x1F8000D2
      scratchpad layout.
    * Backface rejection via NCLIP, double-sided bypass, POLY_FT3 vs POLY_FT4
      packet writes, and addPrim ordering-table links.
"""

import re
import struct
import subprocess
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import patch

from audit_reference import compile_candidate, oracle, reference_bytes
from compare_vehicle_render_prototypes import capture_first_draw, check_image

from test_gte_geometry_asm import FullGteVM
from test_gte_scale_boundaries import (
    ROM_BASE,
    ROM_PATH,
    ROOT,
    _s16,
    _s32,
    _u32,
)

BUILT_BIN = ROOT / "build" / "scus_942.49"
BUILT_MAP = ROOT / "build" / "scus_942.49.map"

PROTOTYPES = (
    ("drawVehiclePrototype40ByteBudget", 0x80010000, 0x3A4),
    ("drawVehiclePrototype76ByteBudget", 0x800103A4, 0x3C0),
    ("drawVehiclePrototype36ByteBudget", 0x80010764, 0x3B8),
)


class ScratchpadGteVM(FullGteVM):
    """Extends FullGteVM with 1 KiB PS1 scratchpad (0x1F800000), RTPT, and NCLIP."""

    def __init__(self, image_bytes):
        super().__init__(image_bytes)
        self.spad = bytearray(0x400)
        # Standard PS1 projection defaults: H=256, OFX=160<<16, OFY=120<<16
        self.gte_ctrl[24] = 160 << 16  # OFX
        self.gte_ctrl[25] = 120 << 16  # OFY
        self.gte_ctrl[26] = 256        # H

    def _buf_off(self, addr):
        a = addr & 0x1FFFFFFF
        if 0x1F800000 <= a < 0x1F800400:
            return self.spad, a - 0x1F800000
        if a >= len(self.mem):
            raise MemoryError(f"OOB access {addr:#x}")
        return self.mem, a

    def r8(self, a):
        buf, off = self._buf_off(a)
        return buf[off]

    def r16(self, a):
        buf, off = self._buf_off(a)
        return struct.unpack_from("<H", buf, off)[0]

    def r32(self, a):
        buf, off = self._buf_off(a)
        return struct.unpack_from("<I", buf, off)[0]

    def w8(self, a, v):
        buf, off = self._buf_off(a)
        buf[off] = v & 0xFF

    def w16(self, a, v):
        buf, off = self._buf_off(a)
        struct.pack_into("<H", buf, off, v & 0xFFFF)

    def w32(self, a, v):
        buf, off = self._buf_off(a)
        struct.pack_into("<I", buf, off, v & 0xFFFFFFFF)

    def _project_one(self, vx, vy, vz):
        rot = self._rot_matrix()
        trx = _s32(self.gte_ctrl[5])
        try_ = _s32(self.gte_ctrl[6])
        trz = _s32(self.gte_ctrl[7])
        mac1 = ((trx << 12) + rot[0][0] * vx + rot[0][1] * vy + rot[0][2] * vz) >> 12
        mac2 = ((try_ << 12) + rot[1][0] * vx + rot[1][1] * vy + rot[1][2] * vz) >> 12
        mac3 = ((trz << 12) + rot[2][0] * vx + rot[2][1] * vy + rot[2][2] * vz) >> 12
        sz = max(0, min(65535, mac3))
        h = self.gte_ctrl[26] & 0xFFFF
        div = (h << 16) // sz if sz > (h // 2) else 0x1FFFF
        sx = (div * max(-32768, min(32767, mac1)) + _s32(self.gte_ctrl[24])) >> 16
        sy = (div * max(-32768, min(32767, mac2)) + _s32(self.gte_ctrl[25])) >> 16
        sx = max(-1024, min(1023, sx))
        sy = max(-1024, min(1023, sy))
        sxy = (sx & 0xFFFF) | ((sy & 0xFFFF) << 16)
        self.gte[12], self.gte[13], self.gte[14] = self.gte[13], self.gte[14], _s32(sxy)
        self.gte[16], self.gte[17], self.gte[18], self.gte[19] = (
            self.gte[17], self.gte[18], self.gte[19], sz
        )
        self.gte[25], self.gte[26], self.gte[27] = _s32(mac1), _s32(mac2), _s32(mac3)

    def exec_insn(self, insn, pc):
        op = (insn >> 26) & 0x3F
        if op == 0x12 and ((insn >> 25) & 1):
            fn = insn & 0x3F
            if fn == 0x30:  # rtpt
                for reg_base in (0, 2, 4):
                    vx = _s16(self.gte[reg_base])
                    vy = _s16(self.gte[reg_base] >> 16)
                    vz = _s16(self.gte[reg_base + 1])
                    self._project_one(vx, vy, vz)
                return None
            if fn == 0x06:  # nclip
                x0, y0 = _s16(self.gte[12]), _s16(self.gte[12] >> 16)
                x1, y1 = _s16(self.gte[13]), _s16(self.gte[13] >> 16)
                x2, y2 = _s16(self.gte[14]), _s16(self.gte[14] >> 16)
                area = x0 * y1 + x1 * y2 + x2 * y0 - x0 * y2 - x1 * y0 - x2 * y1
                self.gte[24] = _s32(area)
                return None
        return super().exec_insn(insn, pc)


@unittest.skipUnless(ROM_PATH.exists() and BUILT_BIN.exists(), "Retail or built binary missing")
class VehicleRenderPrototypesAsmTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.retail = ROM_PATH.read_bytes()
        cls.built = BUILT_BIN.read_bytes()

    def test_exact_retail_spans_symbols_and_single_map_owner(self):
        for name, vram, size in PROTOTYPES:
            off = (vram - 0x80010000) + ROM_BASE
            with self.subTest(routine=name):
                self.assertEqual(self.built[off : off + size], self.retail[off : off + size])

        link_map = BUILT_MAP.read_text()
        for (name, vram, size), budget in zip(PROTOTYPES, (40, 76, 36)):
            owner = f"build/src/vehicle_prototype_{budget}.o"
            symbols = subprocess.check_output(["mipsel-linux-gnu-nm", "-S", owner], text=True)
            self.assertRegex(symbols, rf"(?m)^00000000 {size:08x} T {name}$")
            self.assertRegex(link_map, rf"\.text\s+{vram:#x}\s+{size:#x}\s+{re.escape(owner)}\b")

    def _write_unpadded_spad_matrix(self, vm, spad_off, tx, ty, tz):
        base = 0x1F800000 + spad_off
        # 3x3 Q12 identity (18 B) + unaligned s32 translation at +0x12/+0x16/+0x1A (12 B) = 30 B
        m = (4096, 0, 0, 0, 4096, 0, 0, 0, 4096)
        for i, val in enumerate(m):
            vm.w16(base + 2 * i, val)
        vm.w32(base + 0x12, tx)
        vm.w32(base + 0x16, ty)
        vm.w32(base + 0x1A, tz)

    def _run_scene(
        self,
        vm,
        vram,
        *,
        list_face_count,
        faces,
        part_kinds,
        shade,
        special,
        room_bytes,
    ):
        # Distinct translations in all 6 scratchpad slots to prove selector fallthrough!
        self._write_unpadded_spad_matrix(vm, 0x00, 10, 0, 512)   # kind == 1 (unreachable)
        self._write_unpadded_spad_matrix(vm, 0x1E, 20, 0, 512)   # kind == 3 (unreachable)
        self._write_unpadded_spad_matrix(vm, 0x3C, 30, 0, 512)   # kind == 0 (unreachable)
        self._write_unpadded_spad_matrix(vm, 0x5A, 40, 0, 512)   # kind == 2 (unreachable)
        self._write_unpadded_spad_matrix(vm, 0x78, -64, 0, 512)  # kind < 0
        self._write_unpadded_spad_matrix(vm, 0x96, 64, 0, 512)   # fallback (all kind >= 0)

        order_addr = 0x80120000
        ot_addr = 0x80120020
        cursor_ptr_addr = 0x80120040
        pkt_base = 0x80121000
        limit_addr = pkt_base + room_bytes
        veh_addr = 0x80122000
        list_addr = 0x80122200
        faces_addr = 0x80122400
        verts_addr = 0x80122800

        vm.w8(order_addr, len(part_kinds))
        for index in range(len(part_kinds)):
            vm.w8(order_addr + 1 + index, index)
        # OT initial head = 0x00FFFFFF (end marker)
        vm.w32(ot_addr, 0x00FFFFFF)
        vm.w32(cursor_ptr_addr, pkt_base)

        # RenderVehicle (level 0): lists[0]@+0x00, faces[0]@+0x0C, vertices[0]@+0x18,
        # geometryIndex@+0x34, shade@+0x38, special@+0x40
        vm.w32(veh_addr + 0x00, list_addr)
        vm.w32(veh_addr + 0x0C, faces_addr)
        vm.w32(veh_addr + 0x18, verts_addr)
        vm.w32(veh_addr + 0x34, 0)
        vm.w32(veh_addr + 0x38, shade)
        vm.w32(veh_addr + 0x40, special)

        # PartList: faceCount@+0x04, parts[0]@+0x24 (stride 0x18)
        vm.w32(list_addr + 0x04, list_face_count)
        for index, kind in enumerate(part_kinds):
            part = list_addr + 0x24 + 0x18 * index
            vm.w16(part, 0)  # first face
            vm.w16(part + 2, len(faces))
            vm.w16(part + 4, 0)  # first vertex
            vm.w16(part + 6, 4)
            vm.w8(part + 0x17, kind & 0xFF)

        # 4 vertices forming a clockwise front-facing quad on screen (+Y down):
        # v0=(-20,-20,0), v1=(20,-20,0), v2=(-20,20,0), v3=(20,20,0)
        # (v0,v1,v2) has NCLIP = (x1-x0)(y2-y0) - (y1-y0)(x2-x0) = +40*40 > 0 (front-facing).
        # Reversed (v0,v2,v1) has NCLIP < 0 (back-facing).
        for idx, (vx, vy, vz) in enumerate(((-20, -20, 0), (20, -20, 0), (-20, 20, 0), (20, 20, 0))):
            vm.w16(verts_addr + 8 * idx + 0, vx)
            vm.w16(verts_addr + 8 * idx + 2, vy)
            vm.w16(verts_addr + 8 * idx + 4, vz)
            vm.w16(verts_addr + 8 * idx + 6, 0)

        for i, (color_cmd, uv0, uv1, uv2, uv3, v_idx) in enumerate(faces):
            f = faces_addr + 0x14 * i
            vm.w32(f + 0x00, color_cmd)
            vm.w32(f + 0x04, uv0)
            vm.w32(f + 0x08, uv1)
            vm.w16(f + 0x0C, uv2)
            vm.w16(f + 0x0E, uv3)
            vm.w32(f + 0x10, v_idx)

        # Pass stack arguments 4 (vehicle) & 5 (level=0) at caller sp+0x10 / sp+0x14
        vm.regs[29] = 0x801F0000
        vm.w32(0x801F0010, veh_addr)
        vm.w32(0x801F0014, 0)
        vm.call(vram, order_addr, ot_addr, cursor_ptr_addr, limit_addr)

        end_cursor = vm.r32(cursor_ptr_addr)
        written = bytes(vm.mem[(pkt_base & 0x1FFFFFFF) : (end_cursor & 0x1FFFFFFF)])
        return end_cursor - pkt_base, vm.r32(ot_addr), written, bytes(vm.spad), list(vm.gte)

    def _stock_draft_image(self):
        compiler = oracle.compiler_path("4.4")
        if not compiler.exists():
            self.skipTest("requires stock PsyQ 4.4")
        image = bytearray(self.retail)
        with TemporaryDirectory() as directory, patch.object(oracle, "CC1PSX", compiler):
            for _, address, size in PROTOTYPES:
                seed = f"func_{address:08X}"
                obj = compile_candidate(ROOT / "tools/seeds" / (seed + ".c"), "-O2 -G 8", Path(directory))
                code = reference_bytes(obj, seed, {seed: address}, image=self.retail)
                self.assertLessEqual(len(code), size)
                offset = ROM_BASE + address - 0x80010000
                image[offset:offset + size] = code.ljust(size, b"\0")
        return image

    @unittest.skipUnless((ROOT / "WORLDS/HOLLYWD.TER").is_file() and (ROOT / "CARS/AUGER.CAR").is_file(),
                         "requires Hollywood and Auger")
    def test_stock_drafts_first_unaligned_load(self):
        scene = capture_first_draw(self.retail)
        for image in (self.retail, self._stock_draft_image()):
            rows = check_image(image, "Rev 1", scene)
            self.assertEqual([row[3:6] for row in rows],
                             [("lw", 0x1F80008A, 0), ("lw", 0x1F80008A, 0), ("lw", 0x1F800096, 0)] * 3)

    def test_stock_drafts_matrix_loads_and_projected_packets(self):
        class MatrixTraceVM(ScratchpadGteVM):
            def exec_insn(self, insn, pc):
                if insn >> 26 == 0x23:  # LW from the six matrix slots
                    address = (self.regs[(insn >> 21) & 31] + _s16(insn)) & 0xffffffff
                    if 0x1f800000 <= address < 0x1f8000b4:
                        self.events.append(("lw", address))
                elif insn >> 21 == (0x12 << 5 | 6):  # CTC2
                    self.events.append(("ctc2", (insn >> 11) & 31))
                return super().exec_insn(insn, pc)

        faces = ((0x2C000000, 0x11223344, 0x55667788, 0x1010, 0x2020, 0x03020100),
                 (0xA4000000, 1, 2, 3, 4, 0x00010200),
                 (0x2C000000, 0, 0, 0, 0, 0x03010200))
        draft = self._stock_draft_image()
        for name, address, _ in PROTOTYPES:
            for kinds in ((-1,), (0,), (1,), (2,), (3,), (4,), (0, 1, -1, -1, 4)):
                with self.subTest(leaf=name, kinds=kinds):
                    expected = []
                    previous = None
                    for kind in kinds:
                        base = 0x1f800078 if kind < 0 else 0x1f800096
                        if base != previous:
                            expected.extend(("lw", base + i) for i in (0, 4, 8, 12))
                            expected.extend(("ctc2", i) for i in range(4))
                            expected.extend(("lw", base + i) for i in (16, 18, 22, 26))
                            expected.extend(("ctc2", i) for i in range(4, 8))
                        previous = base
                    results = []
                    for image in (self.retail, draft):
                        vm = MatrixTraceVM(image)
                        vm.events = []
                        result = self._run_scene(vm, address, list_face_count=3 * len(kinds), faces=faces,
                                                 part_kinds=kinds, shade=192, special=1, room_bytes=2048)
                        self.assertEqual(vm.events, expected)
                        self.assertEqual(result[0], 72 * len(kinds))  # one quad and triangle per part
                        results.append((result, vm.gte_ctrl))
                    self.assertEqual(*results)

    def test_packet_room_limits_and_budget_vs_emitted_mismatch(self):
        ft4 = (0x2C000000, 0x00100102, 0x00200304, 0x0506, 0x0708, 0x03020100)
        images = [self.retail, self.built]
        if oracle.compiler_path("4.4").exists():
            images.append(self._stock_draft_image())
        # For two faces, the base, ice and overlay prototypes require 80, 164 and 84 bytes.
        for vram, threshold in ((0x80010000, 80), (0x800103A4, 164), (0x80010764, 84)):
            for room in (threshold, threshold + 1):
                with self.subTest(vram=hex(vram), room=room):
                    results = [self._run_scene(ScratchpadGteVM(image), vram, list_face_count=2,
                                               faces=[ft4, ft4], part_kinds=(0,), shade=0x40,
                                               special=0, room_bytes=room)
                               for image in images]
                    self.assertEqual(results[0][0], 80 if room > threshold else 0)
                    for result in results[1:]:
                        self.assertEqual(result, results[0])

        # 2. Prove reserved-vs-emitted mismatch on 4 POLY_FT4 quads (emits 160 B):
        #    - func_80010764 reserves 4*36+12 = 156 B -> room=157 PASSES and writes 160 B (overruns limit by 3 B!)
        #    - func_800103A4 reserves 4*76+12 = 316 B -> room=316 SKIPS, room=317 writes only 160 B (no POLY_G4/DR_MODE!)
        b_764 = self._run_scene(
            ScratchpadGteVM(self.built), 0x80010764, list_face_count=4, faces=[ft4] * 4,
            part_kinds=(0,), shade=0x40, special=0, room_bytes=157,
        )
        r_764 = self._run_scene(
            ScratchpadGteVM(self.retail), 0x80010764, list_face_count=4, faces=[ft4] * 4,
            part_kinds=(0,), shade=0x40, special=0, room_bytes=157,
        )
        self.assertEqual(b_764, r_764)
        self.assertEqual(b_764[0], 160)  # > room_bytes=157!

        b_3a4_skip = self._run_scene(
            ScratchpadGteVM(self.built), 0x800103A4, list_face_count=4, faces=[ft4] * 4,
            part_kinds=(0,), shade=0x40, special=0, room_bytes=316,
        )
        b_3a4_draw = self._run_scene(
            ScratchpadGteVM(self.built), 0x800103A4, list_face_count=4, faces=[ft4] * 4,
            part_kinds=(0,), shade=0x40, special=0, room_bytes=317,
        )
        self.assertEqual(b_3a4_skip[0], 0)
        self.assertEqual(b_3a4_draw[0], 160)

    def test_shade_clamp_selector_fallthrough_culling_ft3_ft4_and_ot_links(self):
        # Mix of:
        #   0: front-facing POLY_FT4 (code=0x2C, v0,v1,v2,v3)  -> 40 B, len 9
        #   1: back-facing single-sided POLY_FT4 (v0,v2,v1,v3) -> culled by NCLIP
        #   2: back-facing double-sided POLY_FT3 (0x80|0x24)   -> bypasses NCLIP, 32 B, len 7
        #   3: back-facing double-sided POLY_FT4 (0x80|0x2C)   -> bypasses NCLIP via delay-slot entry, 40 B, len 9
        faces = (
            (0x2C000000, 0x11112222, 0x33334444, 0x5555, 0x6666, 0x03020100),
            (0x2C000000, 0x11112222, 0x33334444, 0x5555, 0x6666, 0x03010200),
            (0xA4000000, 0xAAAA1111, 0xBBBB2222, 0xCCCC, 0x0000, 0x00010200),
            (0xAC000000, 0xDDDD3333, 0xEEEE4444, 0xFFFF, 0x7777, 0x03010200),
        )

        # 1. Shade clamp: shade=0xC0 with special=1 (dead special bit must NOT set 0x02000000)
        for vram, expected_shade in ((0x80010000, 0xC0), (0x800103A4, 0x7F), (0x80010764, 0x7F)):
            with self.subTest(vram=hex(vram), test="shade_and_packets"):
                b_res = self._run_scene(
                    ScratchpadGteVM(self.built), vram, list_face_count=4, faces=faces,
                    part_kinds=(0,), shade=0xC0, special=1, room_bytes=512,
                )
                r_res = self._run_scene(
                    ScratchpadGteVM(self.retail), vram, list_face_count=4, faces=faces,
                    part_kinds=(0,), shade=0xC0, special=1, room_bytes=512,
                )
                self.assertEqual(b_res, r_res)
                nbytes, ot_head, pkts, _, _ = b_res
                self.assertEqual(nbytes, 40 + 32 + 40)  # face 1 culled, 3 emitted
                # Verify pkt 0 (FT4), pkt 1 (FT3 @ +40), pkt 2 (FT4 @ +72) tags & command/shade words
                p0_tag, p0_cmd = struct.unpack_from("<II", pkts, 0)
                p1_tag, p1_cmd = struct.unpack_from("<II", pkts, 40)
                p2_tag, p2_cmd = struct.unpack_from("<II", pkts, 72)
                self.assertEqual(p0_tag, 0x09FFFFFF)  # len=9, prev OT=0xFFFFFF
                self.assertEqual(p1_tag, 0x07121000)  # len=7, prev=pkt0 (0x121000)
                self.assertEqual(p2_tag, 0x09121028)  # len=9, prev=pkt1 (0x121028)
                self.assertEqual(ot_head, 0x00121048) # OT head -> pkt2 (0x121048)
                self.assertEqual(p0_cmd, 0x2C000000 | expected_shade)
                self.assertEqual(p1_cmd, 0x24000000 | expected_shade)
                self.assertEqual(p2_cmd, 0x2C000000 | expected_shade)

        # 2. Scratchpad matrix selector fallthrough:
        #    kind = 0, 1, 2, 3, 4 all produce IDENTICAL screen coordinates (from slot 0x96, tx=+64),
        #    while kind = -1 produces shifted coordinates (from slot 0x78, tx=-64)!
        pkts_by_kind = {}
        for kind in (-1, 0, 1, 2, 3, 4):
            b_res = self._run_scene(
                ScratchpadGteVM(self.built), 0x80010000, list_face_count=1, faces=[faces[0]],
                part_kinds=(kind,), shade=0x55, special=0, room_bytes=128,
            )
            r_res = self._run_scene(
                ScratchpadGteVM(self.retail), 0x80010000, list_face_count=1, faces=[faces[0]],
                part_kinds=(kind,), shade=0x55, special=0, room_bytes=128,
            )
            self.assertEqual(b_res, r_res)
            pkts_by_kind[kind] = b_res[2]
        for kind in (1, 2, 3, 4):
            self.assertEqual(pkts_by_kind[kind], pkts_by_kind[0])
        self.assertNotEqual(pkts_by_kind[-1], pkts_by_kind[0])


if __name__ == "__main__":
    unittest.main()
