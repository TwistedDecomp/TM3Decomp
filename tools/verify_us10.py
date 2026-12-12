"""Verify both US images, their function correspondence and the original startup patch."""
import argparse
from collections import Counter, defaultdict
import csv
from hashlib import sha256
import io
from pathlib import Path
import struct
import subprocess

from test_gte_scale_boundaries import MipsArithmeticOverflow, MipsGteVM

REV1 = "c3318fde2878ff86f91030f99a2c89119f35c538c90e2e0694460380fd04a29f"
US10 = "6272d8922853cecf2d163089a0869f3a22bb4161af3c9bc8016d935a7a3bbcec"
LOAD = 0x80010000
LEDGER = Path("docs/us10_functions.csv")
# Includes the fallthrough short-output tail and the internal core that both
# output wrappers call. These two offsets are within the VectorNormalSS export.
# Local source labels in the DTL-S2340 msc02.asm record. The stripped 4.4
# member used for linking exports only the enclosing VectorNormalSS entry.
PRIVATE_NORMAL = {0x8001E47C: "VectorNormalS_entry", 0x8001E49C: "VectorNormal_entry"}
NORMAL = {
    0x8001E430: ("VectorNormalS", 0, 20),
    0x8001E444: ("VectorNormal", 0, 48),
    0x8001E470: ("VectorNormalSS", 0, 12),
    0x8001E47C: ("VectorNormalSS", 0x0C, 36),
    0x8001E49C: ("VectorNormalSS", 0x30, 192),
}


def read_image(path, digest):
    data = path.read_bytes()
    if len(data) != 655360 or sha256(data).hexdigest() != digest:
        raise ValueError(f"{path}: expected SHA-256 {digest}")
    return data


def symbols(elf):
    result = {}
    for line in subprocess.check_output(["mipsel-linux-gnu-nm", "-gn", elf], text=True).splitlines():
        fields = line.split()
        if len(fields) == 3 and fields[1] in ("T", "A"):
            result[fields[2]] = int(fields[0], 16)
    return result


def inventory():
    records = {}
    for filename in ("docs/open_function_inventory.csv", "docs/reference_audit.csv"):
        with open(filename, newline="") as stream:
            for row in csv.DictReader(stream):
                addr = int(row["address"], 16)
                size = int(row["bytes"])
                if addr in records and records[addr][1] != size:
                    raise ValueError(f"conflicting size at {addr:#x}")
                records[addr] = row["function"], size
    return records


def text_at(image, addr, size):
    start = 0x800 + addr - LOAD
    return image[start:start + size]


def check_startup(image, syms, init_geom_offset):
    load, size = struct.unpack_from("<II", image, 0x18)
    vm = MipsGteVM(bytes(0x800))
    offset = load - 0x80000000
    vm.mem[offset:offset + size] = image[0x800:0x800 + size]
    init_call = syms["main"] + init_geom_offset
    if vm.r32(init_call) != 0x0c000000 | ((syms["InitGeom"] >> 2) & 0x3ffffff):
        raise ValueError("expected main to call InitGeom just before the MSC02 patch")
    target = syms["vectorNormalSumInstructions"]
    source = syms["sumT3T4T5"]
    original = (vm.r32(target), vm.r32(target + 4))
    replacement = (vm.r32(source), vm.r32(source + 4))
    if original != (0x016C5820, 0x016D1020) or replacement != (0x016C5821, 0x016D1021):
        raise ValueError("unexpected MSC02 or replacement instruction pair")
    src, dest = 0x80120000, 0x80120010
    for vector, fault in (((-32768, -32768, -32768), target), ((32767, 32767, 10000), target + 4)):
        for i, value in enumerate(vector):
            vm.w32(src + 4 * i, value)
        try:
            vm.call(syms["VectorNormal"], src, dest)
        except MipsArithmeticOverflow as error:
            if error.pc != fault:
                raise ValueError(f"unexpected MSC02 overflow site {error.pc:#x}") from error
        else:
            raise ValueError(f"expected overflow in on-disc MSC02 for {vector}")
    flushed = []

    def flush(machine):
        flushed.append((machine.r32(target), machine.r32(target + 4)))
        return machine.regs[31]

    vm.hooks[syms["FlushCache"]] = flush
    vm.hooks[syms["ResetGraph"]] = lambda machine: 0x80000000
    expected = vm.mem.copy()
    struct.pack_into("<II", expected, target - 0x80000000, *replacement)
    vm.call(init_call + 8)
    if flushed != [replacement] or vm.mem != expected:
        raise ValueError("startup did not install both instructions before FlushCache")

    # Exercise the patched member in the same RAM. Zero and large vectors
    # index data preceding ISQRT, so the complete linked data image matters.
    for vector, scale, output in (
            ((0, 0, 0), 7276, (0, 0, 0)),
            ((32767, 32767, 10000), 4550, (4549, 4549, 1388)),
            ((-32768, -32768, -32768), 4046, (-8092, -8092, -8092))):
        for i, value in enumerate(vector):
            vm.w32(src + 4 * i, value)
            vm.w32(dest + 4 * i, 0xa5a5a5a5)
        square = vm.call(syms["VectorNormal"], src, dest) & 0xffffffff
        actual = struct.unpack_from("<3i", vm.mem, dest - 0x80000000)
        if (square, vm.gte[8], actual) != (sum(x * x for x in vector), scale, output):
            raise ValueError(f"unexpected normalization after startup for {vector}")


def function_map(rev_image, us_image, rev, us):
    by_address = defaultdict(list)
    for name, addr in rev.items():
        by_address[addr].append(name)
    output = io.StringIO()
    writer = csv.writer(output, lineterminator="\n")
    writer.writerow(["rev1_symbol", "rev1_address", "rev1_bytes", "us10_symbol",
                     "us10_address", "us10_bytes", "relationship"])
    calls = Counter()
    callers = set()
    extents = []

    for addr, (label, size) in sorted(inventory().items()):
        names = by_address[addr]
        # Prefer the named source alias when a historical ledger uses func_ADDR.
        candidates = sorted(n for n in names if n in us and not n.startswith(("main_", "func_", "D_"))
                            and "." not in n)
        name = label if label in names and not label.startswith("func_") else next(iter(candidates), label)
        if addr in NORMAL:
            export, offset, us_size = NORMAL[addr]
            address = us[export] + offset
            other = PRIVATE_NORMAL[addr] if offset else export
            name = next(n for n in names if not n.startswith("func_"))
            relation = "SDK internal counterpart" if offset else "SDK entry counterpart"
        else:
            if rev.get(name) != addr:
                raise ValueError(f"Rev 1 symbol {name} at {addr:#x}")
            other = name
            address = us[name]
            us_size = size + (36 if name == "main" else 0)
            before = text_at(rev_image, addr, size)
            after = text_at(us_image, address, us_size)
            relation = "shared object, identical bytes" if before == after else "shared object, relinked"
            if name == "main":
                relation = "shared C with startup patch"
            for pos in range(0, size, 4):
                word, = struct.unpack_from("<I", before, pos)
                callee = 0x80000000 | ((word & 0x03FFFFFF) << 2)
                if word >> 26 != 3 or callee not in NORMAL:
                    continue
                us_pos = pos + (36 if name == "main" and pos >= 0x40 else 0)
                target, = struct.unpack_from("<I", after, us_pos)
                export, offset, _ = NORMAL[callee]
                expected = 0x0C000000 | (((us[export] + offset) >> 2) & 0x03FFFFFF)
                if target != expected:
                    raise ValueError(f"{name}+{pos:#x}: normalization call differs")
                calls[export] += 1
                callers.add(name)
        writer.writerow([name, hex(addr), size, other, hex(address), us_size, relation])
        extents.append((address, address + us_size))

    for export, size in [("InvSquareRoot", 140), ("MatrixNormal", 240)]:
        writer.writerow(["", "", "", export, hex(us[export]), size, "additional SDK export"])
        extents.append((us[export], us[export] + size))
    extents.sort()
    if any(end > start for (_, end), (start, _) in zip(extents, extents[1:])):
        raise ValueError("overlapping original US function ranges")
    if calls != {"VectorNormalSS": 35, "VectorNormalS": 21, "VectorNormal": 12} or len(callers) != 34:
        raise ValueError(f"normalization callers differ: {calls}, {len(callers)} functions")
    return output.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--original", type=Path, help="also compare directly to the original US disc file")
    parser.add_argument("--write-ledger", action="store_true", help="refresh the checked function map")
    args = parser.parse_args()
    rev_image = read_image(Path("build/scus_942.49"), REV1)
    us_image = read_image(Path("build/us10/scus_942.49"), US10)
    if args.original and args.original.read_bytes() != us_image:
        raise ValueError(f"{args.original}: original US executable differs from build")
    rev = symbols("build/scus_942.49.elf")
    us = symbols("build/us10/scus_942.49.elf")
    result = function_map(rev_image, us_image, rev, us)
    check_startup(us_image, us, 0x38)
    if args.write_ledger:
        LEDGER.write_text(result)
    elif result != LEDGER.read_text():
        raise ValueError(f"{LEDGER}: function map differs")
    print("Both 655,360-byte US releases match. Function map, 68 calls and startup patch verified.")


if __name__ == "__main__":
    main()
