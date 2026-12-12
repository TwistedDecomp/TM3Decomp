"""Call the three unreferenced render leaves with one real Auger part order.

Start at drawVehicleParts in a rendered Hollywood frame. Replay the orphaned
leaves in isolated RAM at their own release addresses and check R3000 word
alignment before each memory access. No exception handler is simulated.
"""

import argparse
from hashlib import sha256
from pathlib import Path
import struct

from compare_combat_normalizers import DONORS
from retail_combat_replay import HOLLYWOOD_INPUTS, ROOT, STACK, replay
from retail_render_replay import RenderVM
from test_gte_scale_boundaries import _s16

# Entries were independently located by audit_combat_families (full text).
STARTS = {"Rev 1": 0x80010000, "US original": 0x80010000, "OPM 17": 0x80018B2C}
SIZES = (932, 960, 952)
PART_DRAW = 0x800240B0
ORDER_BUFFER = 0x801EF000
WORD_OPS = {0x23: "lw", 0x2B: "sw", 0x32: "lwc2", 0x3A: "swc2"}


class AddressError(Exception):
    def __init__(self, pc, address, operation):
        self.pc, self.address, self.operation = pc, address, operation


class AlignedVM(RenderVM):
    def exec_insn(self, insn, pc):
        opcode = insn >> 26
        if opcode in WORD_OPS:
            address = (self.regs[(insn >> 21) & 31] + _s16(insn)) & 0xFFFFFFFF
            if address & 3:
                raise AddressError(pc, address, WORD_OPS[opcode])
        return super().exec_insn(insn, pc)


def capture_first_draw(image):
    vm = RenderVM(image)
    captured = []
    def capture(machine):
        if captured:
            return
        args = list(machine.regs[4:8])
        for offset in (16, 20):
            args.append(machine.r32(machine.regs[29] + offset))
        captured.append((args, bytes(machine.mem), bytes(machine.scratch),
                         machine.gte[:], machine.gte_ctrl[:]))
    vm.observers[PART_DRAW] = capture
    replay(vm, 1, HOLLYWOOD_INPUTS[:1], render=True)
    return captured[0]


def check_image(image, release, snapshot):
    start = STARTS[release]
    base, size = struct.unpack_from("<II", image, 0x18)
    code = image[0x800:0x800 + size]
    args, ram, scratch, gte, ctrl = snapshot
    failures = []
    for length in SIZES:
        vm = AlignedVM(image)
        vm.mem[:] = ram
        vm.scratch[:] = scratch
        vm.gte[:], vm.gte_ctrl[:] = gte, ctrl
        text = code[start - base:start - base + length]
        if len(text) != length:
            raise ValueError(f"truncated prototype at {start:#x}")
        vm.mem[start & 0x1FFFFF:(start & 0x1FFFFF) + length] = text
        # Check both absolute cold-tail jumps land in their own retail blocks.
        words = struct.unpack(f"<{length // 4}I", text)
        jumps = [(i * 4, ((start & 0xF0000000) | ((word & 0x3FFFFFF) << 2)) - start)
                 for i, word in enumerate(words) if word >> 26 == 2]
        order, table, cursor, limit, vehicle, level = args
        part_list = vm.r32(vehicle + 4 * level)
        first_of_kind = {}
        for i in range(vm.r8(order)):
            part = vm.r8(order + i + 1)
            kind = vm.r8(part_list + 0x24 + part * 0x18 + 0x17)
            first_of_kind.setdefault("negative" if kind >= 128 else "nonnegative", part)
        before = vm.r32(cursor)
        for label in ("whole live order", "negative", "nonnegative"):
            selected_order = order
            if label != "whole live order":
                vm.w8(ORDER_BUFFER, 1)
                vm.w8(ORDER_BUFFER + 1, first_of_kind[label])
                selected_order = ORDER_BUFFER
            vm.w32(STACK + 16, vehicle)
            vm.w32(STACK + 20, level)
            try:
                vm.call(start, selected_order, table, cursor, limit)
            except AddressError as error:
                failures.append((length, label, error.pc - start, error.operation, error.address,
                                 vm.r32(cursor) - before, tuple(jumps)))
            else:
                raise ValueError(f"{start:#x}: expected an unaligned access for {label}")
        start += length
    return failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("earlier_images", type=Path, nargs="*")
    args = parser.parse_args()
    retail = (ROOT / "SCUS_942.49").read_bytes()
    scene = capture_first_draw(retail)
    baseline = check_image(retail, "Rev 1", scene)
    for row in baseline:
        print(row)
    for path in args.earlier_images:
        image = path.read_bytes()
        donor = DONORS.get(sha256(image).hexdigest())
        if donor is None:
            parser.error(f"unrecognized donor {path}")
        if check_image(image, donor.name, scene) != baseline:
            raise ValueError(f"{donor.name} differs from Rev 1")
        print(f"{donor.name} matches all nine traces and six jump destinations")


if __name__ == "__main__":
    main()
