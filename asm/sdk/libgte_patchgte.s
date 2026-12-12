/*
 * Community-reconstructed SDK assembly for LIBGTE.LIB PATCHGTE (`_patch_gte`,
 * `oldbug`, and `newnonbug`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/gte/gnu/patchgte.s` (`LIBGTE.LIB PATCHGTE: 4.1`, SHA-256
 *     e02892200f6387ca11a0210d502c9891aa76364d5bd9ca14e028bc845bb2c8df).
 *   - Upstream writes `_patch_gte` in `.set reorder` mode for 1994 MIPS GNU
 *     `as` (`move` -> `addu`, branch delay slots scheduled with `addiu $2, 4`).
 *     Explicit `.set noreorder` and `addu` are used here so both stock Sony
 *     `ASPSX 2.77` + `PSYLINK.EXE` and modern GNU `as` emit identical bytes.
 *   - Verified against shipped Sony `LIBGTE.LIB::PATCHGTE` (PsyQ 4.4/4.5/4.7),
 *     PsyQ 4.20 `LIBGTE.LIB.json`, and TM3 retail (`220 / 220 B` exact across
 *     `0x8005CD2C..0x8005CE07`):
 *       _patch_gte             @ 0x8005CD2C (172 B)
 *       oldbug / newnonbug     @ 0x8005CDD8 ( 48 B; previously unnamed func_8005CDD8)
 *   - External retail symbols resolved to preserve TM3's BSS/text layout:
 *       store                -> D_800D81F8 (0x800D81F8)
 *       EnterCriticalSection -> EnterCriticalSection (0x80056AFC)
 *       FlushCache           -> FlushCache (0x80056F2C)
 *       ExitCriticalSection  -> ExitCriticalSection (0x80056B0C)
 *   - Preserves `func_8005CD2C`, `func_8005CDD8`, and `D_8005CDF0` via
 *     `alabel`, and keeps the 4-byte trailing alignment `nop` at `0x8005CE08`
 *     separate in `asm/4D608.s`.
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

glabel _patch_gte
alabel func_8005CD2C
    .set    at
    sw      $31, D_800D81F8
    .set    noat
    jal     EnterCriticalSection
     nop
    addiu   $9, $0, 0x56
    addiu   $10, $0, 0xb0
    jalr    $10
     nop
    lw      $2, 0x18($2)
    nop
    addiu   $2, $2, 40
    addu    $15, $2, $0
    la      $10, oldbug
    la      $9, oldbug_end
1:
    lw      $3, 0($10)
    lw      $11, 0($2)
    addiu   $10, $10, 4
    bne     $3, $11, 3f
     addiu  $2, $2, 4
    bne     $10, $9, 1b
     nop
    addu    $2, $15, $0
    la      $10, newnonbug
    la      $9, newnonbug_end
2:
    lw      $3, 0($10)
    nop
    sw      $3, 0($2)
    addiu   $10, $10, 4
    bne     $10, $9, 2b
     addiu  $2, $2, 4
3:
    jal     FlushCache
     nop
    jal     ExitCriticalSection
     nop
    lw      $31, D_800D81F8
    nop
    j       $31
     nop
endlabel _patch_gte

glabel oldbug
alabel func_8005CDD8
    sw      $1, 4($26)
    sw      $2, 8($26)
    sw      $3, 12($26)
    sw      $31, 124($26)
    mfc0    $3, $14
    nop
oldbug_end:
endlabel oldbug

glabel newnonbug
alabel D_8005CDF0
    sw      $1, 4($26)
    sw      $2, 8($26)
    mfc0    $2, $13
    sw      $3, 12($26)
    mfc0    $3, $14
    sw      $31, 124($26)
newnonbug_end:
endlabel newnonbug
