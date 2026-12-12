# Twisted Metal III decompilation

TM3Decomp rebuilds *Twisted Metal III* for the original PlayStation. Both US retail executables, the Official U.S. PlayStation Magazine Disc 17 demo executable and the retail movie player match the originals byte for byte.

**Bring your own US Rev 1 disc image** (also labeled v1.1). A complete BIN/CUE dump works best. The repository includes the source and verification tools. Game assets, disc images and SDK binaries stay on your machine.

## Build US Rev 1

Follow the [Linux setup guide](docs/BUILD.md) to install the compilers and SDK. Put your CUE and its BIN files together in `disc/`, then run these commands from the repository root.

```sh
make extract
make split
make -j8 check
```

`make extract` verifies the disc revision and imports the executable and 74 files used by the build and tests. To leave the image where it is, use `make extract DISC="/path/to/game.cue"` instead.

A successful build prints `MATCH` and writes the 655,360-byte executable to `build/scus_942.49`.

## Run the matching build in an emulator

With the complete disc in `disc/`, run `make disc` and open the CUE in `build/disc/`. If your image is elsewhere, pass the same `DISC=` path again. This creates a separate copy with the verified executable and preserves all 36 CD audio tracks. The original files stay untouched.

[Other input formats](docs/BUILD.md#choose-your-input) · [Other releases and movie player](docs/BUILD.md#other-builds) · [Tests and verification](docs/BUILD.md#verification)

## Progress

All **804 game functions** in the US Rev 1 executable have C source. Of those, **734** match in plain C or C with PlayStation geometry instructions.

| Game function category | Count |
| --- | ---: |
| Plain C | 711 |
| C with Geometry Transformation Engine (GTE) intrinsics | 23 |
| Mixed C and assembly | 65 |
| Byte-exact C pending review of an unused variable or copy | 5 |
| Assembly only | 0 |

The executable also contains 427 SDK and compiler runtime functions. The separate movie player adds seven game functions. See [how matches are counted](docs/BYTE_MATCH_AUDIT.md) or run `make dashboard` after building to generate `docs/dashboard/index.html`.

## Credits and rights

This is an independent preservation and research project. Twisted Metal III and the PlayStation SDK belong to their respective rights holders. The project incorporates work from [psy-q-decomp](https://github.com/sozud/psy-q-decomp) and a verification patch for [maspsx](https://github.com/mkst/maspsx). See [third-party notices and tool credits](THIRD_PARTY.md) for the scope of those licenses. No project-wide license is granted here.
