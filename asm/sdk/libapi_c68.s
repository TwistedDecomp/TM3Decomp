/*
 * Community-reconstructed SDK assembly for LIBAPI.LIB C68 (`FlushCache`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/api/mips/c68.s` (SHA-256
 *     62a2e63a62748c50cdbb224133e40c3be564062867da6d287a45559b788cea23).
 *   - Verified against shipped Sony `LIBAPI.LIB::C68` (`125 B`, SHA-256
 *     09c3633587284ea8084e1a2cebbc90e11a16ad8833d2ed485291abd2c0e68fe4;
 *     identical across PsyQ 4.4, PsyQ 4.5, and `tools/psyq_lib/libapi.lib`;
 *     PsyQ 2.60-4.70 signatures match; 16 B `.text` SHA-256 bf6f4999...,
 *     12 B function SHA-256 86f1abc2...) and TM3 retail (`12 / 12 B` exact
 *     under both stock Sony `ASPSX 2.77` and `mipsel-linux-gnu-as`).
 *   - Preserves existing caller symbol `func_80056F2C` via `alabel`
 *     (`src/callcond_80062b98.c`, `asm/sdk/*.s`) and trailing 4-byte alignment
 *     in `asm/47738.s` (`0x80056F38`). Earns zero strict assembly-free C credit.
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

glabel FlushCache
alabel func_80056F2C
    addiu   $10, $0, 160
    j       $10
     addiu  $9, $0, 68
endlabel FlushCache
