# Twisted Metal III decompilation

TM3Decomp is a matching decompilation of *Twisted Metal III* for PlayStation (`SCUS-94249`). The reconstructed C and assembly code rebuilds both US retail executables, the demo executable from *Official U.S. PlayStation Magazine* Disc 17, and the retail movie player (`MOVIE_R.MOD`). All four match the originals byte for byte.

The repository contains no disc images, game executables, extracted assets, or SDK binaries. Supply the game files from a legally obtained copy of the US Rev 1 release (v1.1).

## Progress

| US Rev 1 | Progress | Verified |
| --- | ---: | --- |
| Game functions with C source | **100%** | 804 of 804 functions |
| Executable byte match | **100%** | 655,360 of 655,360 bytes |

The function count includes C with inline assembly. It excludes the SDK, compiler runtime and separate movie player. [How we measure progress](docs/BYTE_MATCH_AUDIT.md)

## Build US Rev 1

Check the [Linux prerequisites and PsyQ versions](docs/BUILD.md#install-the-tools). Put your CUE and BIN files in `disc/` and your PsyQ files or archives in `sdk/`. From the repository root, run

```sh
make setup
make extract
make split
make -j8 check
```

`make setup` installs the open-source tools and finds the required PsyQ files by checksum. To keep your SDK collection elsewhere, use `make setup SDK="/path/to/SDKs"`. PsyQ files stay local.

`make extract` verifies the disc revision and imports the executable and 74 files used by the build and tests. To leave the image where it is, use `make extract DISC="/path/to/game.cue"` instead.

`make -j8 check` builds the game executable at `build/scus_942.49` and prints `MATCH` if all 655,360 bytes match the original.

## Creating a playable disc image

1. Run `make disc` to put the rebuilt executable into a copy of your disc image. Your original files stay untouched. If your CUE and BIN files are outside `disc/`, use `make disc DISC="/path/to/game.cue"`.
2. Open the new `.cue` file in `build/disc/` with a PlayStation emulator such as DuckStation.

[Other input formats](docs/BUILD.md#choose-your-input) · [Other releases and movie player](docs/BUILD.md#other-builds) · [Tests and verification](docs/BUILD.md#verification)

## Credits and rights

This is an independent preservation and research project. Twisted Metal III and the PlayStation SDK belong to their respective rights holders. The project incorporates work from [psy-q-decomp](https://github.com/sozud/psy-q-decomp) and a verification patch for [maspsx](https://github.com/mkst/maspsx). See [third-party notices and tool credits](THIRD_PARTY.md) for the scope of those licenses. No project-wide license is granted here.
