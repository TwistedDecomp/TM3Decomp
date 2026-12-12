# Twisted Metal III decompilation

TM3Decomp reconstructs *Twisted Metal III* for the original PlayStation. It reproduces both US retail executables, the Official U.S. PlayStation Magazine Disc 17 demo and the retail movie playback module byte for byte.

This repository contains source, build scripts and verification data. You need your own **US Rev 1 executable** and the [external build tools and SDK archives](docs/BUILD.md). The project does not distribute playable images, disc assets or SDK binaries.

## Build US Rev 1

On x86-64 Linux, follow the [setup guide](docs/BUILD.md) to install the tools and place the inputs. Both US discs use the name `SCUS_942.49`. Check the digest before splitting.

```sh
sha256sum -c docs/rev1_build_inputs.sha256
make split
make -j8 check
```

A successful check prints `MATCH  build/scus_942.49 == SCUS_942.49 (655360 bytes)`. It compares the entire file with your disc copy. The build uses stock compilers.

| Additional target | Command after setup | Output or comparison |
| --- | --- | --- |
| Original US release | `make check-us10` | Verifies both US releases. Optionally set `US10_ORIGINAL` for a direct comparison. |
| OPM 17 demo | `make check-opm17 MOVIE_SDK_DIR=/path/to/rtl42src/LIB` | Verifies the 655,360-byte demo and both US releases. Optionally set `OPM17_ORIGINAL`. |
| Retail movie player | `make check-movie-overlay MOVIE_SDK_DIR=/path/to/rtl42src/LIB` | Checks 83,248 bytes and relocation sites against your `MOVIE_R.MOD`. |

## Reconstruction status

All **804 resident game functions** in US Rev 1 have C source. The remaining 427 functions belong to the SDK or compiler runtime. All 1,231 build without generated function disassembly. The [movie player](overlays/movie/player.c) has seven additional game functions.

| Rev 1 game functions | Count | What the count means |
| --- | ---: | --- |
| Plain C | 711 | Stock PsyQ reproduces the function from C. |
| C with GTE intrinsics | 23 | C uses the PlayStation Geometry Transformation Engine directly. |
| Mixed C and assembly | 65 | The source also uses explicit registers or inline assembly. |
| Byte-exact C held out of strict credit | 5 | The bytes match, but a local variable or copy still lacks an independently established purpose. |
| Assembly only | 0 | No resident game function requires a standalone assembly file. |

The strict C and C+GTE total is **734 of 804**. See the [audit guide](docs/BYTE_MATCH_AUDIT.md), [compiler results](docs/reference_audit.csv), [mixed functions](docs/mixed_source_audit.csv), [held-out decisions](docs/held_out_credits.csv) and [data inventory](docs/data_byte_baseline.csv). Run `make dashboard` after the build to generate a local report in `docs/dashboard/index.html`.

## Explore and verify

- Follow a level from the [battle asset loader](src/battle_asset_load.c) through the [terrain renderer](src/draw_visible_terrain_tiles.c) and [packet helpers](include/terrain_render_pipeline.h).
- Compare [US release layouts](docs/us10_functions.csv) and the [demo function map](versions/opm17/functions.csv).
- Run `make verify` after splitting for the retail checks, data and source audits, and local tests. The [verification guide](docs/BUILD.md#verification) covers optional inputs, compiler comparisons and controller replays.

## Credits and rights

This is an independent preservation and research project. Twisted Metal III and the PlayStation SDK belong to their respective rights holders. The project incorporates work from [psy-q-decomp](https://github.com/sozud/psy-q-decomp) and a verification patch for [maspsx](https://github.com/mkst/maspsx). See [third-party notices and tool credits](THIRD_PARTY.md) for the scope of those licenses. No project-wide license is granted here.
