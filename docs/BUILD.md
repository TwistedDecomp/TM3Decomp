# Build guide

Start with the **US Rev 1** disc (v1.1). The original US release uses the same executable filename but different bytes. You need Rev 1 for the initial split even if you plan to build the earlier release.

Use x86-64 Linux with i386 executable support for the native 32-bit GCC tools. Keep the repository path free of spaces. Disc filenames can contain spaces. Run all commands from the repository root.

## Choose your input

You can import the disc with GNU Make and Python 3 before installing the PlayStation toolchain. Use only files you have permission to use.

| What you have | What to do |
| --- | --- |
| CUE and one or more BINs | Keep the filenames from the CUE. Put them together in `disc/` and run `make extract`, or point directly to the CUE as shown below. |
| Track 01 BIN only | Run `make extract DISC="/path/to/Track 01.bin"`. The data track must use MODE2/2352 with its first sector at offset zero. |
| ISO with 2,048-byte sectors | Run `make extract DISC="/path/to/game.iso"`. The original sector layout must be intact. A data-only image lacks the CD audio tracks. |
| Extracted executable | Place `SCUS_942.49` in the repository root and skip `make extract`. The executable is enough for the retail builds. Disc-dependent tests also need the [listed assets](campaign_assets.csv) at their original paths. |
| CHD or compressed archive | Convert to BIN/CUE or unpack the archive first. |

### Import from another directory

```sh
make extract DISC="/path/to/Twisted Metal III (v1.1).cue"
```

The importer checks the executable and all 74 [asset digests](campaign_assets.csv) before writing files. It places the executable, movie module, images and sound banks in the repository root, plus the files under `CARS/`, `MENU/` and `WORLDS/`. The full-motion videos and music remain on the original disc image. Matching files are reused. If any file differs, the import stops without replacing it.

If you have multiple dumps in `disc/`, specify the CUE explicitly. Keep the original image outside `build/`, which `make clean` removes.

## Install the tools

Install Git, GNU Make, GNU awk as `awk`, Bash, curl, tar, gzip, xz, Python 3 with venv and pip, and a native build environment. GCC must be able to compile and link with `-m32`. On a 64-bit system this usually requires multilib GCC and 32-bit development libraries.

Put your PsyQ files or archives in the ignored `sdk/` directory and run `make setup`. You can also point it at an existing directory or a single archive.

```sh
make setup SDK="/path/to/PlayStation SDKs"
```

Setup installs the public tools under `tools/` without administrator privileges. It uses [old-gcc 0.17](https://github.com/decompals/old-gcc/releases/tag/0.17), [wibo 1.1.0](https://github.com/decompals/wibo/releases/tag/1.1.0), [maspsx](https://github.com/mkst/maspsx/tree/42b862c988fe7a13fe4e7ac0ebec90ed6b9fb763), splat, spimdisasm, libclang and GNU assembler 2.8.1. It uses installed `mipsel-linux-gnu-` binutils when available and builds GNU binutils 2.45 locally otherwise.

- `make setup-tools` installs only the public tools. It needs Internet access.
- `make setup-sdk SDK="/path/to/more/files"` runs only the offline importer. You can repeat it with different directories. It keeps verified files between runs and reports the missing versions, paths and SHA-256 hashes.
- A result of **Retail: 27/27 present** is enough for both US executables. Missing movie or demo inputs do not block the retail build.

## Supply the compilers and SDK

The SDK is separate from the game disc. Supply your own copies. Setup never downloads PsyQ files. It scans subdirectories, ZIP and tar archives. Install `bsdtar` for 7z, RAR and ISO support. If a package contains another disc image or an unsupported archive, unpack it first. Keep `J421PD.ZIP` intact for the demo.

The importer uses the [retail](rev1_build_inputs.sha256) and [optional](extra_build_inputs.sha256) checksums. It copies only matching files to Git-ignored paths under `tools/psyq_real/` and `tools/psyq_lib/`. Original names and capitalization can vary. If a destination already contains a different file, move it aside and retry.

| PsyQ release | Files to look for |
| --- | --- |
| 4.1 (DTL-S2330) | `CC1PSX.EXE`, `LIBCD.LIB` |
| 4.2 | LIBAPI, LIBC2, LIBCARD, LIBCD, LIBCOMB, LIBETC, LIBGPU and LIBSPU archives |
| 4.3 (DTL-S2340) | `CC1PSX.EXE` and `ASPSX.EXE` |
| 4.3.1 controller fix | `PSX/LIB/PATCHES/LIBPAD.LIB` on Programmer Tools CD 2.2E. The base 4.3 file has a different digest. |
| 4.4 (DTL-S2350) | `CC1PSX.EXE`, LIBCD, LIBGTE and LIBPAD |
| 4.5 | `LIBSN.LIB` |
| 4.6 | `CC1PSX.EXE` (also found in the 4.7 distribution) |
| 4.7 | LIBAPI, LIBC2, LIBCARD, LIBCD, LIBCOMB, LIBETC, LIBGPU and LIBGTE archives |

Release labels are search hints. Different packages can carry different files under the same name. The [movie player and demo](#other-builds) need additional 4.2 inputs.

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

## Create a local disc copy

After a matching Rev 1 build, provide the complete CUE and BIN set. Both a single combined BIN and separate track files work. The CUE must reference BIN filenames in the same directory and describe one data track followed by 36 audio tracks.

```sh
make disc DISC="/path/to/Twisted Metal III (v1.1).cue"
```

With one CUE in `disc/`, just run `make disc`. Allow about 620 MiB of free space for the copy. Open the resulting **CUE** under `build/disc/` in a PlayStation emulator. Move that output directory aside before repeating the command.

This target verifies the executable against the data track, writes it at the original sector addresses in a copy, and copies the remaining tracks. It preserves the original movie sectors, music and timing. It only accepts a byte-matching executable. It cannot create missing audio tracks, produce a single data-only ISO with CD audio, or package a modified executable.

## Other builds

Run these after building Rev 1. The original US and demo outputs are checked against their known digests. For direct comparisons, also set `US10_ORIGINAL` or `OPM17_ORIGINAL` to the corresponding file from your disc.

| Target | Command |
| --- | --- |
| Original US executable | `make check-us10` |
| OPM 17 demo executable | `make check-opm17` |
| Retail movie player | `make check-movie-overlay` |

Setup detects the movie and demo files automatically. To use a separate PsyQ 4.2 library directory, append `MOVIE_SDK_DIR="/path/to/rtl42src/LIB"` to either command. The movie needs LIBCD, LIBDS and LIBPRESS archives and a local Rev 1 `MOVIE_R.MOD` for comparison. The demo also needs LIBGTE, LIBAPI and `42PATCH/J421PD.ZIP`.

| Build | SHA-256 |
| --- | --- |
| US Rev 1 · `build/scus_942.49` | `c3318fde2878ff86f91030f99a2c89119f35c538c90e2e0694460380fd04a29f` |
| Original US · `build/us10/scus_942.49` | `6272d8922853cecf2d163089a0869f3a22bb4161af3c9bc8016d935a7a3bbcec` |
| OPM 17 · `build/opm17/SAMP.USA` | `85eed4afbc87bbddbfc27a93fa4b942f52a40199c1bcc4f3abe46c65e7abd8e6` |
| Movie module · `MOVIE_R.MOD` | `d18f8fc163973e24993c7a7f687e5f17dabe6568baf08dda77284eac16940aff` |

## Verification

Run `make -j8 verify` after splitting. Setup includes the Clang bindings for these tests. This checks both US builds, SDK object hashes, source categories, data ranges, relocations and mixed functions, then runs the test suite. To include the disc and demo tests, first run `make extract` and build the demo. Tests can skip when optional inputs are missing. One assembler comparison also needs the optional checkout below.

For a short menu-to-battle comparison, run `python3 tools/compare_campaign_replay.py`. Add `--campaign` to replay Warthog's eight stages using the [controller inputs](../tools/fixtures/warthog-campaign.pad.csv).

**Before pushing**, stage only your source changes and run `make check-assets`. It checks Git's index for ignored paths, binary files and known input hashes, including files added with `git add -f`. Review `git diff --cached` as well. The check cannot identify every form of encoded game data.

### Independent compiler comparisons

For direct Python commands, activate the local tools in the current shell.

```sh
source tools/.venv/bin/activate
export PATH="$PWD/tools/cross/bin:$PATH"
```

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
