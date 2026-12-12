/*
 * MIT License
 *
 * Copyright (c) 2024 the psy-q-decomp contributors
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the " Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the next paragraph) shall be included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */
/*
 * Community-reconstructed SDK assembly for LIBAPI.LIB PATCH (`patch.s`),
 * verified byte-exact against shipped Sony `LIBAPI.LIB::PATCH` and TM3 retail.
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp` (MIT License,
 *     commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`), `src/api/gnu/patch.s`
 *     (`LIBAPI.LIB PATCH: 4.1`, SHA-256
 *     46c8a5f5b6c427896f9e72c7fb7980b63dc52122aef5772dee83a6f303b91006).
 *     Not a vendor-distributed source file; no vendor source for `PATCH` was
 *     found in the searched PsyQ 4.4, PsyQ 4.5, `/tmp/sony-tool.SkoCQW`,
 *     `tools/psyq_lib/`, or `tools/psyq_real/` distributions, and shipped
 *     `PATCH.OBJ` embeds no `rec 28` source-filename record.
 *   - Release verification: `LIBAPI.LIB.json` signatures for PsyQ `4.10`-`4.70`
 *     all match TM3 retail (`3.610`-`4.00` do not); shipped `PATCH.OBJ` (`500 B`,
 *     SHA-256 e0722978a788951f1ef0510e82ed4a86ceafe5e0a463db0b737c1feb6bb65c72)
 *     is identical across PsyQ 4.5, `tools/psyq_lib/libapi.lib`, and
 *     `tm3-psyq-source`.
 *   - Independently verified byte-exact (`152 / 152 B`, `0` diffs across all
 *     three functions) via `cpp` + stock Sony `ASPSX 2.77 -G0` + Sony
 *     `PSYLINK.EXE`, and linked cleanly under `mipsel-linux-gnu-as`:
 *       EnablePAD   @ 0x80056E8C ( 20 B)
 *       DisablePAD  @ 0x80056EA0 ( 20 B)
 *       _patch_pad  @ 0x80056EB4 (112 B)
 *   - External retail symbols resolved to preserve TM3's BSS and strict-C
 *     callers (`src/init_80056b48.c`, `src/init_80056bd8.c`,
 *     `src/wrap3ret1_80056c68.c`, `src/multicall_80056c98.c`) untouched:
 *       store                -> D_800D6848         (0x800D6848; .lcomm +0x0)
 *       ret_adr              -> 0x800D684C         (unused;     .lcomm +0x4)
 *       _start_pad           -> jtbl_800D6850_main (0x800D6850; .lcomm +0x8)
 *       _stop_pad            -> jtbl_800D6854_main (0x800D6854; .lcomm +0xC)
 *       EnterCriticalSection -> func_80056AFC      (0x80056AFC)
 *       FlushCache           -> func_80056F2C      (0x80056F2C)
 *
 * Neighboring `asm/47688.s` (`0x80056E88`, `4 B`), `asm/47724.s`
 * (`0x80056F24`, `8 B` trailing alignment nops), `SysDeqIntRP` (`0x80056E7C`),
 * and `FlushCache` (`0x80056F2C`) remain untouched.
 * Earns zero strict assembly-free C credit.
 */
.include "macro.inc"

.set noreorder
.set noat

.set store, D_800D6848
.set _start_pad, jtbl_800D6850_main
.set _stop_pad, jtbl_800D6854_main

.section .text, "ax"

glabel EnablePAD
alabel func_80056E8C
    lw      $9, _start_pad
    nop
    jr      $9
     nop
endlabel EnablePAD

glabel DisablePAD
alabel func_80056EA0
    lw      $9, _stop_pad
    nop
    jr      $9
     nop
endlabel DisablePAD

glabel _patch_pad
alabel func_80056EB4
    .set    at
    sw      $31, store
    .set    noat
    jal     func_80056AFC           /* EnterCriticalSection */
     nop
    addiu   $9, $0, 87
    addiu   $10, $0, 176
    jalr    $10
     nop
    lw      $2, 364($2)
    addiu   $9, $0, 11
    addi    $3, $2, 2180
    .set    at
    sw      $3, _start_pad
    .set    noat
    addi    $3, $2, 2196
    .set    at
    sw      $3, _stop_pad
    .set    noat
1:
    sw      $0, 1428($2)
    addiu   $2, $2, 4
    addiu   $9, $9, -1
    bne     $9, $0, 1b
     nop
    jal     func_80056F2C           /* FlushCache */
     nop
    lw      $31, store
    nop
    jr      $31
     nop
endlabel _patch_pad
