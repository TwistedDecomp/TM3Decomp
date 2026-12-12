#!/usr/bin/env python3
"""Run the Rev 1 battle replay with one earlier build's MSC02 normalizers.

The CPU runs MSC02 with the two additions installed by donor startup. Its
scale lookup reads the donor image even when the index falls before ISQRT.
Input and output buffers, scratchpad, registers and callers belong to Rev 1.
"""

import argparse
import hashlib
import struct
from collections import Counter
from dataclasses import dataclass
from pathlib import Path

from retail_combat_replay import CombatVM, FRAME_NUMBER, ROOT, replay
from test_vector_normalize_asm import ADDR_NORM_16_16, ADDR_NORM_32_16, ADDR_NORM_32_32


@dataclass(frozen=True)
class Donor:
    name: str
    code: int  # linked start of the 688-byte LIBGTE MSC02 object
    table: int  # start of 192 halfwords
    patch_source: int  # sumT3T4T5 in this executable


DONORS = {
    "6272d8922853cecf2d163089a0869f3a22bb4161af3c9bc8016d935a7a3bbcec":
        Donor("US original", 0x8005B1B4, 0x8008199C, 0x80014500),
    "85eed4afbc87bbddbfc27a93fa4b942f52a40199c1bcc4f3abe46c65e7abd8e6":
        Donor("OPM 17", 0x80066490, 0x8009E080, 0x8001D098),
}
# Offsets of the three public entries in PsyQ 4.4 LIBGTE.LIB::MSC02.
ENTRY_OFFSETS = {ADDR_NORM_32_16: 0x8C, ADDR_NORM_32_32: 0xA0, ADDR_NORM_16_16: 0xD0}


class DonorNormalizeVM(CombatVM):
    def __init__(self, retail, donor_image, donor):
        super().__init__(retail)
        self.load_address, image_size = struct.unpack_from("<II", donor_image, 0x18)
        self.donor_data = memoryview(donor_image)[0x800:0x800 + image_size]
        start = donor.code - self.load_address
        self.code = bytearray(self.donor_data[start:start + 688])
        source = donor.patch_source - self.load_address
        replacement = struct.unpack_from("<II", self.donor_data, source)
        if (struct.unpack_from("<II", self.code, 0x120) != (0x016C5820, 0x016D1020)
                or replacement != (0x016C5821, 0x016D1021)):
            raise ValueError("unexpected MSC02 startup patch")
        struct.pack_into("<II", self.code, 0x120, *replacement)

        # Use the uncached instruction alias to distinguish donor PCs from Rev 1
        # PCs at the same address. JAL keeps the alias and JR returns to Rev 1.
        self.code_pc = donor.code | 0x20000000
        for entry, offset in ENTRY_OFFSETS.items():
            self.hooks[entry] = lambda vm, target=self.code_pc + offset: target
        if struct.unpack_from("<I", self.code, 0x17c)[0] >> 16 != 0x85ad:
            raise ValueError("expected MSC02's scale load into t5")
        self.reading_scale = False

    def fetch_instruction(self, pc):
        offset = pc - self.code_pc
        if 0 <= offset < len(self.code):
            return struct.unpack_from("<I", self.code, offset)[0]
        return super().fetch_instruction(pc)

    def exec_insn(self, insn, pc):
        if pc == self.code_pc + 0x17c:
            self.reading_scale = True
            try:
                return super().exec_insn(insn, pc)
            finally:
                self.reading_scale = False
        return super().exec_insn(insn, pc)

    def r16(self, addr):
        if self.reading_scale:
            offset = addr - self.load_address
            if not 0 <= offset <= len(self.donor_data) - 2:
                raise ValueError(f"MSC02 scale lookup outside donor image at {addr:#x}")
            return struct.unpack_from("<H", self.donor_data, offset)[0]
        return super().r16(addr)


def trace(vm, views):
    calls = Counter()
    zero_returns = []
    greatest_square = 0

    def observe(entry):
        def capture(machine):
            nonlocal greatest_square
            fmt = "<3h" if entry == ADDR_NORM_16_16 else "<3i"
            block, offset = machine._buf_off(machine.regs[4])
            vector = struct.unpack_from(fmt, block, offset)
            # IR1..3 consume the signed low halves even for a word input.
            v = tuple(((x + 32768) & 65535) - 32768 for x in vector)
            square = sum(x * x for x in v)
            greatest_square = max(greatest_square, square)
            site = machine.regs[31] - 8
            calls[site, entry] += 1
            if square == 0:
                ra = machine.regs[31]
                out = machine.regs[5]
                def returned(m):
                    del m.observers[ra]
                    result, offset = m._buf_off(out)
                    fmt = "<3i" if entry == ADDR_NORM_32_32 else "<3h"
                    zero_returns.append((m.r32(FRAME_NUMBER), site, m.regs[2],
                                         struct.unpack_from(fmt, result, offset), m.gte[8]))
                if ra in machine.observers:
                    raise RuntimeError(f"overlapping return observation at {ra:#x}")
                machine.observers[ra] = returned
        return capture

    for entry in ENTRY_OFFSETS:
        vm.observers[entry] = observe(entry)
    frames = replay(vm, views)
    return frames, calls, greatest_square, zero_returns


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("earlier_exes", type=Path, nargs="+")
    args = parser.parse_args()
    retail = (ROOT / "SCUS_942.49").read_bytes()
    baseline = {views: trace(CombatVM(retail), views) for views in (1, 2)}
    for path in args.earlier_exes:
        image = path.read_bytes()
        donor = DONORS.get(hashlib.sha256(image).hexdigest())
        if donor is None:
            parser.error(f"{path} has an unrecognized donor image hash")
        for views, (frames, calls, largest, zeros) in baseline.items():
            actual, visits, square, returns = trace(DonorNormalizeVM(retail, image, donor), views)
            if (actual, visits, square) != (frames, calls, largest):
                raise SystemExit(f"{donor.name}, {views} view(s): frame, call or squared-length divergence")
            if [r[:-1] for r in returns] != [r[:-1] for r in zeros]:
                raise SystemExit(f"{donor.name}, {views} view(s): zero-vector result divergence")
            if [r[-1] for r in returns] != [7276] * len(zeros):
                raise SystemExit(f"{donor.name}, {views} view(s): unexpected zero-vector IR0")
            print(f"{donor.name}, {views} view(s): {len(frames)} equal frames, "
                  f"{sum(calls.values())} normalizations at {len(calls)} sites, max squared length {largest:#x}")
            for base, other in zip(zeros, returns):
                frame, site, value, out, ir0 = base
                print(f"  frame {frame}, {site:#x}: return {value}, vector {out}, IR0 {ir0} -> {other[-1]}")


if __name__ == "__main__":
    main()
