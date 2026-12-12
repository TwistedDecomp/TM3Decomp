"""Check the complete guarded tail transfer before ASPSX assembles a vector length."""
from pathlib import Path
import re
import sys


PROTOTYPES = {
    "drawVehiclePrototype40ByteBudget",
    "drawVehiclePrototype76ByteBudget",
    "drawVehiclePrototype36ByteBudget",
}

TAILS = {
    "gteNormalizeVec32To16": ("j normalizeAndStoreVec16", "nop"),
    "gteNormalizeVec32To32": ("jr $7", "nop"),
    "normalizeAndStoreVec16": ("jr $7", "nop"),
    "gteVecLength": ("j SquareRoot0", "addu $4,$4,$10"),
    "gteVecLengthQ12": ("j SquareRoot12", "addu $4,$4,$10"),
    "vec32LengthQ12": ("j sqrtQ12", "add $4,$4,$8"),
    "vec32Length": ("j sqrt64Fixed", "addu $4,$4,$12"),
}


def check_tail(assembly, name):
    lines = [" ".join(line.split()) for line in assembly.splitlines() if line.strip()]
    if name == "drawVisibleTerrainTiles":
        prefix = ["j .Llink_packet", "addiu $1,$0,0x20", ".set reorder", ".set at"]
    elif name in PROTOTYPES:
        prefix = ["j .Lpoly_ft3", "nop", ".set reorder", ".set at"]
    elif name == "gteNormalizeVec16To16":
        # Three loads are its entire text before the adjacent short-store entry.
        prefix = ["lh $8,0($4)", "lh $9,2($4)", "lh $10,4($4)", "#APP"]
    else:
        prefix = ["#APP", ".set noreorder", *TAILS[name], ".set reorder"]
    expected = [*prefix, ".if 0",
                "#NO_APP", "j $31", ".end " + name, "#APP", ".endif"]
    conditionals = [line for line in lines if re.match(r"\.(?:if\w*|else\w*|endif)\b", line)]
    if lines[-len(expected):] != expected or conditionals != [".if 0", ".endif"]:
        raise ValueError(f"{name}: expected only the implicit return inside the guarded tail")


if __name__ == "__main__":
    check_tail(Path(sys.argv[1]).read_text(), sys.argv[2])
