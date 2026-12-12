/*
 * Community-reconstructed SDK assembly for LIBAPI.LIB C114 (`_96_remove`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/api/mips/c114.v26.s` (SHA-256
 *     80c7bac8a292c3d7336958a79925116d63a448a8ddc22df97bd885de0312355b; identical
 *     12-byte stub body in `src/api/gnu/c114.s`).
 *   - Verified against PsyQ `4.20` `LIBAPI.LIB.json` `C114.OBJ` (`32 B`: 8-byte
 *     PsyQ 4.2 release stamp `50 73 00 21 AD 36 42 00` at `0x8006014C` + 12 B
 *     `_96_remove` stub at `0x80060154` SHA-256 d3eefd25... + 12 B zero pad at
 *     `0x80060160`) and TM3 retail (`12 / 12 B` exact under stock `ASPSX 2.77`
 *     + `PSYLINK.EXE` and GAS).
 *   - Preserves caller symbol `func_80060154` via `alabel` (`src/func_8005FC20.c`),
 *     preceding 8-byte PsyQ 4.2 version stamp in `asm/5094C.s` (`0x8006014C`),
 *     and trailing 12-byte padding in `asm/50960.s` (`0x80060160`). Earns zero
 *     strict assembly-free C credit.
 *
 * Upstream copyright and license notice (`sozud/psy-q-decomp/LICENSE`):
 *
 * MIT License
 *
 * Copyright (c) 2024 the psy-q-decomp contributors
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the " Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the next
 * paragraph) shall be included in all copies or substantial portions of the
 * Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
.include "macro.inc"

.set noreorder
.set noat

.section .text, "ax"

glabel _96_remove
alabel func_80060154
    addiu   $10, $0, 160
    j       $10
     addiu  $9, $0, 114
endlabel _96_remove
