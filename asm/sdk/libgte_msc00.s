/*
 * Community-reconstructed SDK assembly for LIBGTE.LIB MSC00 (`InitGeom`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/gte/gnu/msc00.s` (`LIBGTE.LIB MSC00: 4.1 4.3 4.4 4.6`, SHA-256
 *     8bcb59bbab40b1b4f46ba219496def58506fb41d25c4627d80ebdb53021e1ec2; identical
 *     128-byte body in `src/gte/mips/msc00.v37.s`, SHA-256 a29e07d5...).
 *   - Upstream omits the `j $31` delay-slot `nop` (relying on section
 *     16-byte zero-padding); spelled explicitly here.
 *   - Verified against PsyQ `4.20` `LIBGTE.LIB.json` `MSC00.OBJ` (8-byte PsyQ
 *     4.20 release stamp `50 73 09 21 AD 42 42 00` at `0x8005B18C`), shipped
 *     Sony `LIBGTE.LIB::MSC00` (PsyQ 4.4/4.5/4.7), and TM3 retail (`128 / 128 B`
 *     exact at `0x8005B194..0x8005B213`, SHA-256 `6a3b7bc57350e8c8...`) under
 *     both stock Sony `ASPSX 2.77 -G0` + `PSYLINK.EXE` and GAS.
 *   - External retail symbols resolved to preserve TM3's data/text layout:
 *       SAVERA     -> D_800817C0 (0x800817C0, 16-byte .data section)
 *       _patch_gte -> _patch_gte (0x8005CD2C)
 *   - Preserves caller symbol `func_8005B194` via `alabel` (`src/main.c`),
 *     preceding 8-byte PsyQ 4.20 release stamp in `asm/4B98C.s` (`0x8005B18C`),
 *     and trailing 8-byte alignment padding in `asm/4BA14.s` (`0x8005B214`).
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

glabel InitGeom
alabel func_8005B194
    .set    at
    sw      $31, D_800817C0
    .set    noat
    jal     _patch_gte
     nop
    lw      $31, D_800817C0
    nop
    mfc0    $2, $12
    lui     $3, 0x4000
    or      $2, $2, $3
    mtc0    $2, $12
    nop
    addiu   $8, $0, 341
    ctc2    $8, $29
    nop
    addiu   $8, $0, 256
    ctc2    $8, $30
    nop
    addiu   $8, $0, 1000
    ctc2    $8, $26
    nop
    addiu   $8, $0, -4194
    ctc2    $8, $27
    nop
    lui     $8, 0x140
    ctc2    $8, $28
    nop
    ctc2    $0, $24
    ctc2    $0, $25
    nop
    j       $31
     nop
endlabel InitGeom
