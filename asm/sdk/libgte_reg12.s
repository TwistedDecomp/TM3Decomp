/*
 * Community-reconstructed SDK assembly for LIBGTE.LIB REG12 (`SetGeomOffset`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/gte/mips/reg12.s` (SHA-256
 *     5ff8019de034921043ceb305975a0959fe1b5103d175e4f1439f375b0865a630).
 *   - Upstream omits the `j $31` delay-slot `nop` (relying on `ecoff2psyq.py`'s
 *     16-byte section zero-padding); spelled explicitly here.
 *   - Also corroborated by TM1 byte identity (`docs/gte_sdk_assembly.csv`,
 *     TM1 `0x8015D34C` `SetGeomOffset`, `C:\BASE410\GEOMASM.S` lineage).
 *   - Verified byte-exact (`24 / 24 B` at `0x8005BC5C..0x8005BC73`, SHA-256
 *     `9aa95b09a0c5f31d...`) against shipped Sony `LIBGTE.LIB::REG12`
 *     (PsyQ 4.4/4.5/4.7), PsyQ 4.20 `LIBGTE.LIB.json`, and TM3 retail under
 *     both stock Sony `ASPSX 2.77 -G0` and GAS.
 *   - Preserves caller symbol `func_8005BC5C` via `alabel` (`src/vehicle_hud.c`,
 *     `src/viewport_setup.c`, `src/level_preview_lighting.c`) and trailing
 *     8-byte alignment padding in `asm/4C474.s` (`0x8005BC74`).
 *   - Earns zero strict assembly-free C credit.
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

glabel SetGeomOffset
alabel func_8005BC5C
    sll     $4, $4, 16
    sll     $5, $5, 16
    ctc2    $4, $24
    ctc2    $5, $25
    j       $31
     nop
endlabel SetGeomOffset
