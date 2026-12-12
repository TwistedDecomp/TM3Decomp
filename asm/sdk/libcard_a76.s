/*
 * Community-reconstructed SDK assembly for LIBCARD.LIB A76 (`StopCARD2`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/card/mips/a76.v36.s` (SHA-256
 *     66e3ca8d41cf9408afc35ddc6dba8e5be7525edae13bb27edc3e1e10a03ecc6b).
 *   - Verified against shipped Sony `LIBCARD.LIB::A76` (PsyQ 4.4/4.5 sigs,
 *     4.5/local archive, 16 B `.text` SHA-256 dc68b38c..., 12 B function
 *     SHA-256 0bbe6cf1...) and TM3 retail (`12 / 12 B` exact under stock
 *     `ASPSX 2.77` and GAS).
 *   - Preserves caller symbol `func_80056FCC` via `alabel` and trailing 4-byte
 *     alignment in `asm/477D8.s`. Earns zero strict assembly-free C credit.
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

glabel StopCARD2
alabel func_80056FCC
    addiu   $10, $0, 176
    j       $10
     addiu  $9, $0, 76
endlabel StopCARD2
