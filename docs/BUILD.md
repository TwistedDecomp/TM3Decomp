# Building and verifying TM3Decomp

Use an x86-64 Linux host with i386 executable support. The native GCC 2.7.2 tools require a kernel that can run 32-bit ELF files. Use a checkout path without spaces. Run commands from the repository root.

## Install the tools

Install Git, GNU Make, GNU awk as `awk`, Bash, curl, Python 3 with venv and pip, and the `mipsel-linux-gnu-` binutils. The verified host used binutils 2.45. Building the historical assembler also requires a native C build environment.

```sh
python3 -m venv tools/.venv
tools/.venv/bin/pip install 'splat64[mips]==0.40.0' 'spimdisasm==1.40.3'
git clone https://github.com/mkst/maspsx.git tools/maspsx-upstream
git -C tools/maspsx-upstream checkout --detach 42b862c988fe7a13fe4e7ac0ebec90ed6b9fb763
bash tools/build_gas_281.sh
```

The last step builds GNU assembler 2.8.1 under `tools/gas-2.8.1/`. The script accepts a local GNU binutils 2.8.1 tarball as its first argument and verifies the archive digest.

## Supply local inputs

Use only materials you have permission to use. Check the [input manifest](rev1_build_inputs.sha256) for exact paths, capitalization and SHA-256 digests.

| Path | Required input |
| --- | --- |
| `SCUS_942.49` | The executable extracted from a US Rev 1 disc. |
| `tools/old-gcc/` | Linux [decompals GCC 2.7.2-psx](https://github.com/decompals/old-gcc/releases) preprocessor as `cpp` and stock compiler as `cc1.original`. |
| `tools/psyq_real/` | Executable [wibo](https://github.com/decompals/wibo), stock PsyQ 4.1, 4.3, 4.4 and 4.6 compilers, and the 4.3 ASPSX.EXE assembler. |
| `tools/psyq_lib/` | The manifest's SDK archives at the root and under 4.1, 4.2, 4.3.1, 4.4 and 4.5. |

The game units use PsyQ 4.4. Other versions reproduce particular SDK routines. No compiler patch is required. The build uses a local SDK archive for SNMAIN, imports selected SDK members and compiles the three game save icon frames from local Rev 1 data. [Startup conversion](../tools/extract_startup.py) · [SDK data sections](sdk_data_sections.csv) · [Save icon extraction](../tools/extract_card_icon.py)

## Build and check

```sh
sha256sum -c docs/rev1_build_inputs.sha256
make tools-check
make split
make -j8 check
make -q build/scus_942.49
```

Run `make split` separately before the build so Make can discover generated sources. It replaces generated files below `asm/` and writes linker inputs and assembler includes. Keep your own changes outside those generated paths. Run it again after changing the split configuration. The final command exits zero when the build is up to date.

The complete file comparison should print `MATCH`. The verified host reports warnings about call-clobbered registers for code with fixed register bindings and a section attribute warning for `src/format_defaults.c`. Investigate any new compiler or relocation warnings.

| Build | SHA-256 |
| --- | --- |
| US Rev 1 · `build/scus_942.49` | `c3318fde2878ff86f91030f99a2c89119f35c538c90e2e0694460380fd04a29f` |
| Original US · `build/us10/scus_942.49` | `6272d8922853cecf2d163089a0869f3a22bb4161af3c9bc8016d935a7a3bbcec` |
| OPM 17 · `build/opm17/SAMP.USA` | `85eed4afbc87bbddbfc27a93fa4b942f52a40199c1bcc4f3abe46c65e7abd8e6` |
| Movie module · `MOVIE_R.MOD` | `d18f8fc163973e24993c7a7f687e5f17dabe6568baf08dda77284eac16940aff` |

The [additional Make targets](../README.md#build-us-rev-1) use the same Rev 1 setup. For the movie and demo, point `MOVIE_SDK_DIR` at the PsyQ 4.2 library directory. The movie needs LIBCD, LIBDS and LIBPRESS archives and a local Rev 1 `MOVIE_R.MOD` for comparison. The demo also needs LIBGTE, LIBAPI and `42PATCH/J421PD.ZIP`. Keep this directory outside `build/` so it survives `make clean`.

## Verification

After splitting, run `make -j8 verify`. The tests and declaration audits require Python's `clang.cindex` bindings and a matching libclang installation available to `python3`. The target checks both US builds, SDK object hashes, source classifications, data ranges, relocations and the mixed-source audit. It also runs the tests under `tools/`. Tests that need optional assets or builds can skip.

To exercise the disc-dependent checks, place the Rev 1 disc folders and files listed in [campaign_assets.csv](campaign_assets.csv) at their original paths below the repository root. Build the demo before running the three-version tests. Run `python3 tools/compare_campaign_replay.py` for a short comparison or add `--campaign` for Warthog's eight stages. The [controller inputs](../tools/fixtures/warthog-campaign.pad.csv) contain button masks and sample counts.

Use the pinned secondary assembler checkout below to reproduce the independent compiler ledger. This optional patch is separate from the normal build.

```sh
git -C tools/maspsx-upstream worktree add --detach ../maspsx-sdata 42b862c988fe7a13fe4e7ac0ebec90ed6b9fb763
git -C tools/maspsx-sdata apply --whitespace=nowarn ../../patches/maspsx-extern-sdata.patch
python3 tools/audit_reference.py > build/reference_audit.csv
cmp docs/reference_audit.csv build/reference_audit.csv
python3 tools/compare_source_constructs.py
python3 tools/compare_source_constructs.py --held-frames
```

The last two commands intentionally compile alternative implementations that differ from retail. Their source fixtures live under `tools/seeds/` and `tools/fixtures/`. Neither directory supplies linked code. To check shared function declarations and data types, run `python3 tools/audit_direct_call_types.py` and `python3 tools/audit_shared_data_types.py`.
