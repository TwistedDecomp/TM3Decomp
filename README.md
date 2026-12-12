# Twisted Metal III decompilation

TM3Decomp rebuilds *Twisted Metal III* for the original PlayStation. Both US retail executables, the Official U.S. PlayStation Magazine Disc 17 demo executable and the retail movie player match the originals byte for byte.

## Progress

| US Rev 1 | Progress | Verified |
| --- | ---: | --- |
| Game functions with C source | **100%** | 804 of 804 functions |
| Executable byte match | **100%** | 655,360 of 655,360 bytes |

The function count includes C with inline assembly. It excludes the SDK, compiler runtime and separate movie player. [How we measure progress](docs/BYTE_MATCH_AUDIT.md)

## Build US Rev 1

**Bring your own US Rev 1 disc image** (also labeled v1.1). A complete BIN/CUE dump works best. The repository includes the source and verification tools. Game assets, disc images and SDK binaries stay on your machine.

Follow the [Linux setup guide](docs/BUILD.md) to install the compilers and SDK. Put your CUE and its BIN files together in `disc/`, then run these commands from the repository root.

```sh
make extract
make split
make -j8 check
```

`make extract` verifies the disc revision and imports the executable and 74 files used by the build and tests. To leave the image where it is, use `make extract DISC="/path/to/game.cue"` instead.

`make -j8 check` builds the game executable at `build/scus_942.49` and prints `MATCH` if all 655,360 bytes match the original.

## Playing in an emulator

1. **Create a playable disc image.** Run `make disc` to put the rebuilt executable into a copy of your disc image. Your original files stay untouched. If your CUE and BIN files are outside `disc/`, use `make disc DISC="/path/to/game.cue"`.
2. **Start the game.** Open the new `.cue` file in `build/disc/` with a PlayStation emulator such as DuckStation.

[Other input formats](docs/BUILD.md#choose-your-input) · [Other releases and movie player](docs/BUILD.md#other-builds) · [Tests and verification](docs/BUILD.md#verification)

## Credits and rights

This is an independent preservation and research project. Twisted Metal III and the PlayStation SDK belong to their respective rights holders. The project incorporates work from [psy-q-decomp](https://github.com/sozud/psy-q-decomp) and a verification patch for [maspsx](https://github.com/mkst/maspsx). See [third-party notices and tool credits](THIRD_PARTY.md) for the scope of those licenses. No project-wide license is granted here.
