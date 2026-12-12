/*
 * Community-reconstructed SDK assembly for LIBAPI.LIB A36 (`EnterCriticalSection`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/api/mips/a36.s` (SHA-256
 *     55b834e82aa994a433a479f12aa517c37d4d7fbe677709f283ebba6f18ea0209).
 *   - Upstream omits the `j $31` delay-slot `nop`, relying on `ecoff2psyq.py`'s
 *     16-byte section zero-padding; spelled explicitly below (and verified as
 *     `syscall 0` + `nop` under stock Sony `ASPSX 2.77`, `16 / 16 B` exact).
 *   - Verified against shipped Sony `LIBAPI.LIB::A36` (PsyQ 4.4 / 4.5 / local,
 *     16 B `.text` SHA-256 505f018057cab576fce3e80a248467f5c8ad5e14c7d2289869e453ad092ef931)
 *     and TM3 retail (`16 / 16 B` exact).
 *   - Preserves existing caller symbol `func_80056AFC` via `alabel`. Earns zero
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

glabel EnterCriticalSection
alabel func_80056AFC
    addiu   $4, $0, 1
    syscall
    j       $31
     nop
endlabel EnterCriticalSection
