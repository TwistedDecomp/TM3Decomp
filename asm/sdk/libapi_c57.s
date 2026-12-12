/*
 * Community-reconstructed SDK assembly for LIBAPI.LIB C57 (`InitHeap`).
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp`
 *     (commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`),
 *     `src/api/mips/c57.s` (SHA-256
 *     ddd838a8e799b9464031a877b8d0fdebf32b1b154b306625cdf027afaf953a96).
 *   - Verified against shipped Sony `LIBAPI.LIB::C57` (`123 B`, SHA-256
 *     e13cb6cd6e5c30e0dfca6ffbc5d9a880a6d7ddee0505c7def55898184d33f87b;
 *     identical across PsyQ 4.4, PsyQ 4.5, and `tools/psyq_lib/libapi.lib`;
 *     PsyQ 3.00-4.70 signatures match; 16 B `.text` SHA-256 b2a341cc...,
 *     12 B function SHA-256 4487ee30...) and TM3 retail (`12 / 12 B` exact
 *     under both stock Sony `ASPSX 2.77` and `mipsel-linux-gnu-as`).
 *   - Preserves existing caller symbol `func_8006249C` via `alabel`
 *     (`tools/extract_startup.py`) and trailing 4-byte alignment in `asm/52CA8.s`
 *     (`0x800624A8`). Earns zero strict assembly-free C credit.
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

glabel InitHeap
alabel func_8006249C
    addiu   $10, $0, 160
    j       $10
     addiu  $9, $0, 57
endlabel InitHeap
