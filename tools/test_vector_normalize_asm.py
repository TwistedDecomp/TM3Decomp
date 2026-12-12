"""Verification tests for the five mixed-source normalization routines (0x8001E430-0x8001E54C).

Entry points executed:
  - Assembled build/scus_942.49 vs unmodified retail SCUS_942.49:
    * gteNormalizeVec32To16 (0x8001E430, 20 B; alias func_8001E430)
    * gteNormalizeVec32To32 (0x8001E444, 44 B; alias func_8001E444)
    * gteNormalizeVec16To16 (0x8001E470, 12 B; alias func_8001E470)
    * Shared tail func_8001E47C (0x8001E47C, 32 B) & core func_8001E49C (0x8001E49C, 176 B)

Callees hooked:
  - None (leaf GTE routines; lookup table vectorNormInvSqrtTable at 0x8007DD58 is read
    directly from the loaded image).

Comparison basis:
  - Compares assembled build/scus_942.49 bytes, ELF/linker-map boundaries, return values,
    output buffers (disjoint and in-place), and observable GTE registers (IR0..IR3,
    MAC1..MAC3, LZCS, LZCR) against unmodified retail SCUS_942.49 and independent
    reference arithmetic matching tools/seeds/vector_normalize.h.
"""

import re
import struct
import subprocess
import unittest
from pathlib import Path

from test_gte_scale_boundaries import (
    MipsGteVM,
    ROM_BASE,
    ROM_PATH,
    ROOT,
    _lzcs_count,
    _s16,
    _s32,
    _u32,
)

BUILT_BIN = ROOT / "build" / "scus_942.49"
BUILT_MAP = ROOT / "build" / "scus_942.49.map"

ADDR_NORM_32_16 = 0x8001E430
ADDR_NORM_32_32 = 0x8001E444
ADDR_NORM_16_16 = 0x8001E470
ADDR_NORM_TAIL = 0x8001E47C
ADDR_NORM_CORE = 0x8001E49C
ADDR_NORM_END = 0x8001E54C
ADDR_TABLE = 0x8007DD58


def ref_normalize_core(x, y, z, table):
    """Independent reference implementation of func_8001E49C's GTE + table algorithm."""
    ix, iy, iz = _s16(x), _s16(y), _s16(z)
    sqlen = _u32(ix * ix + iy * iy + iz * iz)
    lz = 0 if (sqlen & 0x80000000) else _lzcs_count(sqlen)
    lz_even = lz & 0xFFFE
    shift = lz_even - 24
    idx = _u32(sqlen << shift) if shift >= 0 else (sqlen >> (-shift))
    idx = _s32(idx) - 64
    if idx < 0:
        idx = 0
    scale = table[idx]
    shift_out = ((31 - lz_even) >> 1) & 31
    mac = (_s32(scale * ix), _s32(scale * iy), _s32(scale * iz))
    out = tuple(m >> shift_out for m in mac)
    return _s32(sqlen), out, scale, mac, _s32(sqlen), _lzcs_count(sqlen)


@unittest.skipUnless(ROM_PATH.exists() and BUILT_BIN.exists(), "Retail or built binary missing")
class VectorNormalizeAsmTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.retail = ROM_PATH.read_bytes()
        cls.built = BUILT_BIN.read_bytes()
        off = (ADDR_TABLE - 0x80010000) + ROM_BASE
        cls.table = struct.unpack_from("<192h", cls.retail, off)

    def test_exact_retail_text_and_five_symbol_boundaries(self):
        off = (ADDR_NORM_32_16 - 0x80010000) + ROM_BASE
        size = ADDR_NORM_END - ADDR_NORM_32_16
        self.assertEqual(size, 284)
        self.assertEqual(self.built[off : off + size], self.retail[off : off + size])

        link_map = BUILT_MAP.read_text()
        address = ADDR_NORM_32_16
        for stem, symbol, length in (
            ("norm_long_short", "gteNormalizeVec32To16", 20),
            ("norm_long_long", "gteNormalizeVec32To32", 44),
            ("norm_short_short", "gteNormalizeVec16To16", 12),
            ("norm_store_short", "normalizeAndStoreVec16", 32),
            ("norm_register_core", "normalizeGteRegisterVector", 176),
        ):
            owner = f"build/src/{stem}.o"
            listing = subprocess.check_output(["mipsel-linux-gnu-nm", "-S", owner], text=True)
            self.assertRegex(listing, rf"(?m)^00000000 {length:08x} T {symbol}$")
            self.assertRegex(link_map, rf"\.text\s+{address:#x}\s+{length:#x}\s+{re.escape(owner)}\b")
            address += length
        self.assertEqual(address, ADDR_NORM_END)
        self.assertRegex(link_map, r"0x8007dd58\s+vectorNormInvSqrtTable\b")
        ld_script = (ROOT / "scus_942.49.ld").read_text()
        for alias, target in (
            ("func_8001E430", "gteNormalizeVec32To16"),
            ("func_8001E444", "gteNormalizeVec32To32"),
            ("func_8001E470", "gteNormalizeVec16To16"),
            ("D_8007DD58", "vectorNormInvSqrtTable"),
        ):
            self.assertIn(f"PROVIDE({alias} = {target});", ld_script)

    def _run_entry(self, image, entry, vec, in_16, out_16, in_place=False):
        vm = MipsGteVM(image)
        in_addr = 0x80120000
        out_addr = in_addr if in_place else 0x80120100
        for i, v in enumerate(vec):
            if in_16:
                vm.w16(in_addr + 2 * i, v)
            else:
                vm.w32(in_addr + 4 * i, v)
        ret = vm.call(entry, in_addr, out_addr)
        if out_16:
            out = tuple(_s16(vm.r16(out_addr + 2 * i)) for i in range(3))
        else:
            out = tuple(_s32(vm.r32(out_addr + 4 * i)) for i in range(3))
        gte_obs = (
            vm.gte[8],
            vm.gte[9],
            vm.gte[10],
            vm.gte[11],
            vm.gte[25],
            vm.gte[26],
            vm.gte[27],
            vm.gte[30],
            vm.gte[31],
        )
        return ret, out, gte_obs

    def test_normalization_cases_retail_built_and_reference(self):
        cases_32 = [
            (0, 0, 0),              # zero-vector clamp -> table[0]=0x1000, out=(0,0,0)
            (1, 0, 0),              # minimal unit axis
            (1, 1, 0),              # documented (1,1,0) edge case
            (4096, 0, 0),           # Q12 unit axis
            (-300, 400, -500),      # mixed signs
            (32767, 32767, 1),      # sqlen = 0x7FFF0003 (just below bit 31)
            (32767, 32767, 10000),  # sqlen = 0x85F3E102 >= 0x80000000 (high-bit path!)
            (-32768, -32768, -32768),  # sqlen = 0xC0000000 (max high-bit squared length)
            (32768, 0, 0),          # s16 truncation -> IR1=-32768, sqlen=0x40000000
        ]
        for entry, in_16, out_16 in (
            (ADDR_NORM_32_16, False, True),
            (ADDR_NORM_32_32, False, False),
            (ADDR_NORM_16_16, True, True),
        ):
            for vec in cases_32:
                if in_16 and any(v < -32768 or v > 32767 for v in vec):
                    continue
                for in_place in (False, True):
                    with self.subTest(entry=hex(entry), vec=vec, in_place=in_place):
                        r_ret, r_out, r_gte = self._run_entry(
                            self.retail, entry, vec, in_16, out_16, in_place=in_place
                        )
                        b_ret, b_out, b_gte = self._run_entry(
                            self.built, entry, vec, in_16, out_16, in_place=in_place
                        )
                        self.assertEqual((b_ret, b_out, b_gte), (r_ret, r_out, r_gte))

                        ref_ret, ref_out, ref_scale, ref_mac, ref_lzcs, ref_lzcr = ref_normalize_core(
                            vec[0], vec[1], vec[2], self.table
                        )
                        exp_out = tuple(_s16(v) for v in ref_out) if out_16 else ref_out
                        self.assertEqual(b_ret, ref_ret)
                        self.assertEqual(b_out, exp_out)
                        self.assertEqual(b_gte[0], ref_scale)
                        self.assertEqual(b_gte[4:7], ref_mac)
                        self.assertEqual(b_gte[7:9], (ref_lzcs, ref_lzcr))


if __name__ == "__main__":
    unittest.main()
