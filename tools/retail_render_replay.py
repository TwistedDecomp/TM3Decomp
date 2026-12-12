"""Record the linked GPU packets produced by a rendered retail combat frame."""

from collections import Counter
from dataclasses import dataclass
from hashlib import sha256
import struct

from retail_combat_replay import CombatVM, _return
from test_gte_scale_boundaries import _s16, _s32


# GTE unsigned reciprocal approximation. Generate the 257-entry UNR seed table.
UNR = tuple(max(0, ((0x40000 // (i + 256) + 1) >> 1) - 257) for i in range(257))


def projection_ratio(h, z):
    if h >= 2 * z:
        return 0x1FFFF
    shift = 16 - z.bit_length()
    normalized = z << shift
    estimate = 257 + UNR[(normalized - 0x8000 + 64) >> 7]
    correction = (0x2000080 - estimate * normalized) >> 8
    reciprocal = (estimate * correction + 128) >> 8
    return min(0x1FFFF, ((h << shift) * reciprocal + 0x8000) >> 16)


@dataclass(frozen=True)
class SubmittedFrame:
    head: int
    links: int
    packet_types: tuple  # (first GPU command byte, number of nonempty tags)
    digest: str  # DMA addresses, tags, and all payloads in submission order


def read_ordering_table(vm, head):
    address = head & 0xFFFFFF
    seen = set()
    counts = Counter()
    digest = sha256()
    while address != 0xFFFFFF:
        if address & 3 or address in seen or address + 4 > len(vm.mem):
            raise ValueError(f"invalid ordering-table link {address:#x}")
        seen.add(address)
        tag = vm.r32(address)
        words = tag >> 24
        end = address + 4 + 4 * words
        if end > len(vm.mem):
            raise ValueError(f"GPU packet exceeds RAM at {address:#x}")
        digest.update(struct.pack("<I", address))
        digest.update(vm.mem[address:end])
        if words:
            counts[vm.r32(address + 4) >> 24] += 1
        address = tag & 0xFFFFFF
    return SubmittedFrame(head, len(seen), tuple(sorted(counts.items())), digest.hexdigest())


class RenderVM(CombatVM):
    def __init__(self, image):
        super().__init__(image)
        self.submissions = []
        self.hooks[0x80058DDC] = self.clear_table  # GPU driver reverse DMA
        self.hooks[0x80057E3C] = self.submit_table  # DrawOTag
        self.hooks[0x800595A8] = lambda m: m.regs[31]  # GPU control write
        for pc in (0x8005650C, 0x8005652C):  # BIOS critical section
            self.hooks[pc] = lambda m: m.regs[31]
        self.observers[0x8003E084] = self.signal_frame_ready

    @staticmethod
    def clear_table(vm):
        base, length = vm.regs[4:6]
        for index in range(length):
            address = base + 4 * index
            vm.w32(address, (address - 4) & 0xFFFFFF if index else 0xFFFFFF)
        return _return(vm, length)

    @staticmethod
    def submit_table(vm):
        vm.submissions.append(read_ordering_table(vm, vm.regs[4]))
        return vm.regs[31]

    @staticmethod
    def signal_frame_ready(vm):
        vm.w32(0x8007E9D8, 2)  # elapsedVerticalBlanks
        vm.w32(0x8007E9DC, 1)  # drawSyncComplete

    def _limit(self, value, lo, hi, flag):
        if lo <= value <= hi:
            return value
        self.gte_ctrl[31] |= 1 << flag
        return min(hi, max(lo, value))

    def _mac0(self, value):
        if value > 0x7FFFFFFF:
            self.gte_ctrl[31] |= 1 << 16
        if value < -0x80000000:
            self.gte_ctrl[31] |= 1 << 15
        self.gte[24] = _s32(value)

    def _project(self, vertex, shift, lower):
        xy, z = self.gte[vertex:vertex + 2]
        vector = _s16(xy), _s16(xy >> 16), _s16(z)
        for i, row in enumerate(self._gte_mat(0)):
            acc = _s32(self.gte_ctrl[5 + i]) << 12
            for coefficient, component in zip(row, vector):
                acc += coefficient * component
                if not -(1 << 43) <= acc < 1 << 43:
                    self.gte_ctrl[31] |= 1 << ((30 if acc > 0 else 27) - i)
                    acc = ((acc + (1 << 43)) % (1 << 44)) - (1 << 43)
            value = _s32(acc >> shift)
            self.gte[25 + i] = value
            self.gte[9 + i] = self._limit(value, lower, 32767, 24 - i)
        depth = self._limit(acc >> 12, 0, 65535, 18)
        self.gte[16:20] = self.gte[17:20] + [depth]
        h = self.gte_ctrl[26] & 65535
        if h >= 2 * depth:
            self.gte_ctrl[31] |= 1 << 17
        ratio = projection_ratio(h, depth)
        screen = []
        for i in range(2):
            pos = self.gte_ctrl[24 + i] + self.gte[9 + i] * ratio
            self._mac0(pos)
            screen.append(self._limit(pos >> 16, -1024, 1023, 14 - i))
        xy = (screen[0] & 65535) | (screen[1] & 65535) << 16
        self.gte[12:16] = [self.gte[13], self.gte[14], xy, xy]
        return ratio

    def exec_insn(self, insn, pc):
        command = insn & 63
        if insn >> 25 != 0x25 or command not in (1, 6, 0x2D, 0x2E, 0x30):
            return super().exec_insn(insn, pc)
        self.gte_ctrl[31] = 0
        if command in (1, 0x30):  # RTPS / RTPT
            for vertex in ((0,) if command == 1 else (0, 2, 4)):
                ratio = self._project(vertex, 12 if insn & (1 << 19) else 0,
                                      0 if insn & (1 << 10) else -32768)
            cue = self.gte_ctrl[28] + _s16(self.gte_ctrl[27]) * ratio
            self._mac0(cue)
            self.gte[8] = self._limit(cue >> 12, 0, 4096, 12)
        elif command == 6:  # NCLIP
            xy = self.gte[12:15]
            x0, x1, x2 = map(_s16, xy)
            y0, y1, y2 = (_s16(p >> 16) for p in xy)
            self._mac0(x0 * (y1 - y2) + x1 * (y2 - y0) + x2 * (y0 - y1))
        else:  # AVSZ3 / AVSZ4
            first, scale = (17, 29) if command == 0x2D else (16, 30)
            depth = _s16(self.gte_ctrl[scale]) * sum(v & 65535 for v in self.gte[first:20])
            self._mac0(depth)
            self.gte[7] = self._limit(depth >> 12, 0, 65535, 18)
        if self.gte_ctrl[31] & 0x7F87E000:
            self.gte_ctrl[31] |= 1 << 31
