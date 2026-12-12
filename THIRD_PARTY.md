# Third-party notices

These notices apply to the identified components. They do not grant rights to the original game, its assets, Sony or SN Systems development materials, or the project as a whole.

## Material in this tree

| Component | Use | License and attribution |
| --- | --- | --- |
| [sozud/psy-q-decomp](https://github.com/sozud/psy-q-decomp/tree/a3f7da2fa389e904d2a5b67e70cdbb68ca549310) | The 41 assembly files under [asm/sdk](asm/sdk) adapt community reconstructions for the local linker. Each identifies the upstream source. The project also consulted the reconstructed SDK routines when checking C implementations. | Copyright (c) 2024 the psy-q-decomp contributors. [MIT license](LICENSES/psy-q-decomp.txt). Preserve this notice with the relevant sources. |
| [mkst/maspsx](https://github.com/mkst/maspsx/tree/42b862c988fe7a13fe4e7ac0ebec90ed6b9fb763) | [Small-data patch](patches/maspsx-extern-sdata.patch) against the pinned upstream revision, for the optional secondary assembler audit. The normal build uses an unmodified external checkout. | Copyright (c) 2023 Mark Street. [MIT license](LICENSES/maspsx.txt). Preserve this notice with the patch. |

## External software and data

Install these separately under their own terms. The [build guide](docs/BUILD.md) and [checksum manifest](docs/rev1_build_inputs.sha256) identify the inputs.

- [splat](https://github.com/ethteck/splat) and [spimdisasm](https://github.com/Decompollaborate/spimdisasm) split the local executable and generate linker inputs and assembler includes.
- [GNU Binutils](https://www.gnu.org/software/binutils/), [decompals old-gcc](https://github.com/decompals/old-gcc), [wibo](https://github.com/decompals/wibo), maspsx and locally supplied PsyQ tools compile, assemble and link the targets.
- The SDK object readers consume local archives. In particular, [the startup converter](tools/extract_startup.py) reads SNMAIN from the user's LIBSN archive. The save-card artwork comes from the user's executable during the build.
- Optional development and research tools include [asm-differ](https://github.com/simonlindholm/asm-differ), [decomp-permuter](https://github.com/simonlindholm/decomp-permuter), [GhidraMCP](https://github.com/LaurieWired/GhidraMCP) and [Clang](https://clang.llvm.org/). They are separate projects.

Keep the original files, installed tools, split outputs, extracted data and rebuilt executables local. The repository contains code and descriptive data reconstructed from the game. No official endorsement or authorization is implied.
