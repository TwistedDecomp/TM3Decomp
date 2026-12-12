/*
 * Community-reconstructed SDK assembly for LIBCARD.LIB A80 (`_new_card`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/card/mips/a80.s` (SHA-256
 *     5166c3ced38a6bd56fcd4abe8dfdaa04b681a3fd06ee8720f8864b3bc1efaaee).
 *   - Verified against shipped Sony `LIBCARD.LIB::A80` (PsyQ 4.4/4.5 sigs,
 *     4.5/local archive, 16 B `.text` SHA-256 9899f3f1..., 12 B function
 *     SHA-256 b840e8f3...) and TM3 retail (`12 / 12 B` exact under stock
 *     `ASPSX 2.77` and GAS).
 *   - Preserves caller symbol `func_80056A0C` via `alabel` and trailing 4-byte
 *     alignment in `asm/47218.s`. Earns zero strict assembly-free C credit.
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

glabel _new_card
alabel func_80056A0C
    addiu   $10, $0, 176
    j       $10
     addiu  $9, $0, 80
endlabel _new_card
