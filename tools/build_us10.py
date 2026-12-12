"""Link the original US disc executable with the project's shared relocatable objects."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import subprocess

from psyq_text_object import as_elf
from verify_sdk_text import read_member

OUT = Path("build/us10")
MEMBER_HASH = "89486b01bba8acd073474e8b41b5dde500bedb852fa43301071969f2daa021e8"


def replace_once(text, before, after):
    if text.count(before) != 1:
        raise ValueError(f"expected one layout entry for {before!r}")
    return text.replace(before, after)


def sdk_object(archive):
    member = read_member(archive, "MSC02")
    if sha256(member).hexdigest() != MEMBER_HASH:
        raise ValueError(f"{archive}: expected the PsyQ 4.4 MSC02 member")
    sizes = {"InvSquareRoot": 0x8C, "VectorNormalS": 0x14, "VectorNormal": 0x30,
             "VectorNormalSS": 0xF0, "MatrixNormal": 0xF0}
    (OUT / "msc02.o").write_bytes(as_elf(member, symbol_sizes=sizes,
                                         allow_data_section=True, allow_multi_text_exports=True))


def shared_layout():
    script = Path("scus_942.49.ld").read_text()
    script = script.replace("build/src/main.o(", "build/us10/src/main.o(")
    script = replace_once(script, "build/asm/header.o(.data)", "build/us10/header.o(.data)")
    script = replace_once(script, "_gp = 0x800894C0", "_gp = D_800894C0")

    # First reference to FlushCache now comes from game startup. Move its
    # existing SDK body and the four-byte member padding as one contribution.
    flush = "        build/asm/sdk/libapi_c68.o(.text);\n"
    pad = "        build/asm/47738.o(.text);\n"
    script = replace_once(script, flush + pad, "")
    first_sdk = "        build/sdkobj/libapi_a40.o(.text);"
    script = replace_once(script, first_sdk, flush + pad + first_sdk)

    for section, following in [(".text", "libgte44_msc09"), (".data", "libgte44_mtx_006")]:
        line = f"        build/sdkobj/{following}.o({section});"
        script = replace_once(script, line, f"        build/us10/msc02.o({section});\n" + line)
    script = re.sub(r"^ *build/src/norm_(?:long_short|long_long|short_short|store_short|register_core)\.o\(\.\w+\);\n", "", script, flags=re.M)
    script = replace_once(script, "build/src/vector_norm_table.o(.data);", "")
    script = replace_once(script, "PROVIDE(D_8007DD58 = vectorNormInvSqrtTable);", "")
    for symbol, address in [("normalizeAndStoreVec16", "8001E47C"),
                            ("normalizeGteRegisterVector", "8001E49C")]:
        script = replace_once(script, f"PROVIDE(func_{address} = {symbol});", "")

    # The file ends at the same sector boundary after a larger initialized image.
    # Leave the final all-zero file padding to the linker's existing FILL(0).
    script = replace_once(script, "build/asm/data/7B2F0.sdata.o(.sdata);",
                          ". = ABSOLUTE(0x800AF800);")
    script = replace_once(script, "INCLUDE config/runtime_bss.ld",
                          "us10StorageShift = ABSOLUTE(main_SDATA_START) - 0x80087C7C;\n"
                          "    INCLUDE build/us10/runtime_bss.ld")
    return script + """
gteNormalizeVec32To16 = VectorNormalS;
gteNormalizeVec32To32 = VectorNormal;
gteNormalizeVec16To16 = VectorNormalSS;
vectorNormalSumInstructions = VectorNormalSS + 0x50;
"""


def storage_layout():
    # All startup-cleared RAM shifts by the initialized image size difference.
    # Hardware addresses, scratchpad addresses and small scalar extents stay fixed.
    def place(match):
        value = int(match[0], 16)
        if 0x80089AB8 <= value <= 0x800D8CC8:
            return f"({match[0]} + us10StorageShift)"
        return match[0]

    pattern = r"0x[0-9a-fA-F]+"
    runtime = re.sub(pattern, place, Path("config/runtime_bss.ld").read_text())
    (OUT / "runtime_bss.ld").write_text(runtime)
    symbols = re.sub(pattern, place, Path("undefined_syms_auto.txt").read_text())
    # These two external symbols point inside shared SDK members.
    symbols = replace_once(symbols, "= 0x8005721C;", "= _ExitCard + 0x70;")
    symbols = replace_once(symbols, "= 0x8005CDF0;", "= newnonbug;")
    (OUT / "symbols.ld").write_text(symbols)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="PsyQ 4.4 LIBGTE.LIB")
    args = parser.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    sdk_object(args.archive)
    header = replace_once(Path("asm/header.s").read_text(), ".word 0x8006231C",
                          ".word __SN_ENTRY_POINT")
    (OUT / "header.s").write_text(header)
    subprocess.run(["mipsel-linux-gnu-as", "-EL", "-mips1", "-no-pad-sections",
                    "-o", OUT / "header.o", OUT / "header.s"], check=True)
    (OUT / "scus.ld").write_text(shared_layout())
    storage_layout()
    elf = OUT / "scus_942.49.elf"
    binary = OUT / "scus_942.49"
    subprocess.run(["mipsel-linux-gnu-ld", "-EL", "--no-check-sections", "-nostdlib",
                    "-T", OUT / "scus.ld", "-T", OUT / "symbols.ld",
                    "-Map", elf.with_suffix(".map"), "-o", elf], check=True)
    subprocess.run(["mipsel-linux-gnu-objcopy", "-O", "binary", elf, binary], check=True)


if __name__ == "__main__":
    main()
