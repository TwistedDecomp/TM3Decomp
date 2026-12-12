/*
 * Community-reconstructed SDK assembly for LIBAPI.LIB A54 (`close`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/api/mips/a54.s` (SHA-256
 *     374b3fdca7e518c0faf80a652b480501b23d24d8c30213f38cf6a92e72732dfb).
 *   - Verified against shipped Sony `LIBAPI.LIB::A54` (PsyQ 4.4 / 4.5 / local,
 *     16 B `.text` SHA-256 f0a4980c..., 12 B function SHA-256 be611437...) and
 *     TM3 retail (`12 / 12 B` exact under stock `ASPSX 2.77` and GAS).
 *   - Preserves caller symbol `func_8005657C` via `alabel` and trailing 4-byte
 *     alignment in `asm/46D88.s`. Earns zero strict assembly-free C credit.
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

glabel close
alabel func_8005657C
    addiu   $10, $0, 176
    j       $10
     addiu  $9, $0, 54
endlabel close
