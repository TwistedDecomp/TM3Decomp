"""Compare the four native GPF batches in the game and PsyQ RotMatrix_gte."""

import argparse
from collections import Counter
import hashlib
import itertools
from pathlib import Path
import struct
import tempfile

from audit_reference import reference_bytes
from compare_combat_normalizers import DONORS
from compare_source_constructs import identity_sites
from compare_tm3_versions import parse_psx_exe
from psyq_libmatch import parse_lnk
from retail_combat_replay import CombatVM, ROOT
from test_gte_scale_boundaries import _s16
from verify_sdk_text import read_member

SDK_LIB = ROOT / "tools/psyq_lib/4.4/libgte.lib"
LIB_SHA256 = "419696c4f45156775e29f476ecee3daddd11bb82359004d9af7ef61ffc6493a2"
RETAIL = ROOT / "SCUS_942.49"
SDK_CODE, ANGLES, MATRIX = 0x80110000, 0x80112000, 0x80112200
INPUT_ANGLES = (-2048, -1024, -700, 0, 300, 700, 1024, 2047)
XTREME_DEMO_SHA256 = "22a598a1de4e8c1c94ccc4027d060dcd8e01536a0039d96a62e28b62e92be431"


def compare_xtreme_family(retail, demo):
    """Check both inline callers and the full seven-function rotation unit."""
    sites = list(identity_sites(demo))
    if len(sites) != 3 or sum(site[-1] for site in sites) != 1:
        raise ValueError("expected two inline writers and one callable identity")
    for pc, reg, base, offsets, returns in sites:
        if returns:
            leaf = pc
            continue
        if (reg, base, offsets) != (8, 16, (4, 12, 0, 8, 16)):
            raise ValueError("unexpected inline identity")
        for offset, target, size in ((24, 0x8005BB6C, 48), (32, 0x8005BBFC, 32)):
            jump, delay = demo.read_words(pc + offset, 2)
            if jump >> 26 != 3 or delay != 0x02002021:  # jal, move a0,s0
                raise ValueError("expected matrix argument and direct SDK call")
            address = ((pc + offset + 4) & 0xf0000000) | ((jump & 0x3ffffff) << 2)
            if demo.read_bytes(address, size) != retail.read_bytes(target, size):
                raise ValueError("SDK matrix setter differs")
    original = retail.read_words(0x80014128, 250)
    other = demo.read_words(leaf, 250)
    different = {i for i, (a, b) in enumerate(zip(original, other)) if a != b}
    loads = (32, 444, 548, 648, 760)
    if different != {offset // 4 + word for offset in loads for word in (0, 1)}:
        raise ValueError("rotation unit differs outside the five table references")
    for offset in loads:
        tables = []
        for exe, words in ((retail, original), (demo, other)):
            hi, lo = words[offset // 4:offset // 4 + 2]
            if (hi >> 16, lo >> 16) != (0x3c03, 0x2463):  # lui v1; addiu v1,v1
                raise ValueError("unexpected trig table address instructions")
            address = ((hi & 0xffff) << 16) + _s16(lo)
            table = exe.read_bytes(address, 16384)
            if table is None:
                raise ValueError("trig table outside image")
            tables.append(table)
        if tables[0] != tables[1]:
            raise ValueError("trig table contents differ")
    return leaf


def compare_rotation(image, archive, game):
    if hashlib.sha256(archive.read_bytes()).hexdigest() != LIB_SHA256:
        raise ValueError("expected PsyQ 4.4 LIBGTE")
    vm = CombatVM(b"")
    load, size = struct.unpack_from("<II", image, 0x18)
    vm.mem[load & 0x1FFFFF:(load & 0x1FFFFF) + size] = image[0x800:0x800 + size]
    table = ((vm.r32(game + 4) & 65535) << 16) + _s16(vm.r32(game + 8))
    sections, names, exports, _, _ = parse_lnk(read_member(archive, "CSTBL"), 0)
    [(sid, offset)] = [(sid, offset) for sid, offset, name in exports if name == "rcossin_tbl"]
    data = sections[sid][offset:]
    if names[sid] != ".data" or len(data) != 16384 or vm.mem[table & 0x1FFFFF:(table & 0x1FFFFF) + len(data)] != data:
        raise ValueError("game's own trig-table operand does not resolve to CSTBL")
    with tempfile.TemporaryDirectory() as work:
        member = Path(work) / "RMAT_01.obj"
        member.write_bytes(read_member(archive, "RMAT_01"))
        code = reference_bytes(member, "RotMatrix_gte", {"RotMatrix_gte": SDK_CODE, "rcossin_tbl": table})
    vm.mem[SDK_CODE & 0x1FFFFF:(SDK_CODE & 0x1FFFFF) + len(code)] = code
    suffix = bytes(vm.mem[(game & 0x1FFFFF) + 0x168:(game & 0x1FFFFF) + 416])
    if len(code) != 528 or code[0x1D8:] != suffix:
        raise ValueError("unexpected rotation assembly suffix")

    batches = []
    def read_ir(m):
        batches.append(tuple(m.gte[9:12]))
    for entry, length in ((game, 416), (SDK_CODE, len(code))):
        sites = [pc for pc in range(entry, entry + length, 4)
                 if vm.r32(pc) >> 25 == 0x25 and vm.r32(pc) & 63 == 0x3D]
        if len(sites) != 4:
            raise ValueError("expected four GPF batches")
        for pc in sites:
            vm.observers[pc + 4] = read_ir

    def run(entry, args):
        batches.clear()
        for i in range(32):
            vm.w8(MATRIX + i, 0xAA)
        if vm.call(entry, *args) & 0xFFFFFFFF != MATRIX:
            raise ValueError("rotation builder did not return destination")
        memory, offset = vm._buf_off(MATRIX)
        if memory[offset + 18:offset + 32] != bytes([0xAA]) * 14:
            raise ValueError("rotation builder changed padding or translation")
        return struct.unpack_from("<9h", memory, offset), tuple(batches)

    counts = Counter()
    for angles in itertools.product(INPUT_ANGLES, repeat=3):
        for i, value in enumerate(angles):
            vm.w16(ANGLES + 2 * i, value)
        matrix, game_ir = run(game, (*angles, MATRIX))
        expected, sdk_ir = run(SDK_CODE, (ANGLES, MATRIX))
        cells = tuple(i for i in range(9) if matrix[i] != expected[i])
        regs = tuple((stage + 1, ir + 1) for stage in range(4) for ir in range(3)
                     if game_ir[stage][ir] != sdk_ir[stage][ir])
        counts[cells, regs] += 1
        if angles == (0, 0, 1024):
            quarter_turn = (matrix[1], expected[1])
    return table, quarter_turn, counts


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("earlier_images", type=Path, nargs="*")
    parser.add_argument("--archive", type=Path, default=SDK_LIB)
    args = parser.parse_args()
    for path in [RETAIL, *args.earlier_images]:
        image = path.read_bytes()
        entry = 0x80014144
        if hashlib.sha256(image).hexdigest() == XTREME_DEMO_SHA256:
            leaf = compare_xtreme_family(parse_psx_exe(RETAIL), parse_psx_exe(path))
            print(f"{path.name}: two inline writers with verified SDK callees, "
                  f"1000-byte rotation unit at {leaf:#010x}, five relocated table addresses")
            entry = leaf + 28
        elif path != RETAIL:
            donor = DONORS.get(hashlib.sha256(image).hexdigest())
            if donor is None:
                parser.error(f"unrecognized donor {path}")
            if donor.name == "OPM 17":
                entry = 0x8001CCDC
        table, quarter, counts = compare_rotation(image, args.archive, entry)
        print(f"{path.name} CSTBL={table:#010x}, +90 degree m[1]={quarter}, differences={dict(counts)}")


if __name__ == "__main__":
    main()
