/*
 * Community-reconstructed SDK assembly for LIBAPI.LIB A07 (`DeliverEvent`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/api/mips/a07.s` (SHA-256
 *     bfd40e0966c81af191087117817fc0c98c80653b7199585121a6e18106f032be).
 *   - Verified against shipped Sony `LIBAPI.LIB::A07` (PsyQ 4.4 / 4.5 / local,
 *     16 B `.text` SHA-256 1649362cdd2b6d2dbb17c6e881b19a2a2b4da5254ba5764cc1b9db5aee1677df,
 *     12 B function SHA-256 1f3d5e03...) and TM3 retail (`12 / 12 B` exact
 *     under both stock Sony `ASPSX 2.77` and `mipsel-linux-gnu-as`).
 *   - Preserves existing caller symbol `func_8005D15C` via `alabel` and
 *     adjacent 4-byte padding in `asm/4D958.s` and `asm/4D968.s`. Earns zero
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

glabel DeliverEvent
alabel func_8005D15C
    addiu   $10, $0, 176
    j       $10
     addiu  $9, $0, 7
endlabel DeliverEvent
