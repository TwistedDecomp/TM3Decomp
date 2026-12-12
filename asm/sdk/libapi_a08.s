/*
 * Community-reconstructed SDK assembly for LIBAPI.LIB A08 (`OpenEvent`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/api/mips/a08.s` (SHA-256
 *     7b7b15d20b194aa854b92b455d65bd99dcf9e3383c2e1e1a9c0bd6769f9243d1).
 *   - Verified against shipped Sony `LIBAPI.LIB::A08` (PsyQ 4.4 / 4.5 / local,
 *     16 B `.text` SHA-256 aa2854c7ca7498981559c2cfb0cf50c38dc043d106fa21e86877f5e27aa9139e,
 *     12 B function SHA-256 836f0e0a...) and TM3 retail (`12 / 12 B` exact
 *     under both stock Sony `ASPSX 2.77` and `mipsel-linux-gnu-as`).
 *   - Preserves existing caller symbol `OpenEvent` (`src/spu_start.c`) and
 *     trailing 4-byte alignment in `asm/50F98.s`. Earns zero strict
 *     assembly-free C credit.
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

glabel OpenEvent
    addiu   $10, $0, 176
    j       $10
     addiu  $9, $0, 8
endlabel OpenEvent
