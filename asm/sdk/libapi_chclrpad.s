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
 * Community-reconstructed SDK assembly for LIBAPI.LIB CHCLRPAD (`chclrpad.s`),
 * verified byte-exact against shipped Sony `LIBAPI.LIB::CHCLRPAD` and TM3 retail.
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp` (MIT License,
 *     commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`), `src/api/gnu/chclrpad.s`
 *     (`LIBAPI.LIB CHCLRPAD: 4.1`, SHA-256
 *     e1358ee45caeb22d5711cfd8e58033f13bb80ead63ecdebf4783fe83905c4cbe).
 *     Not a vendor-distributed source file; no vendor source for `CHCLRPAD` was
 *     found in the searched PsyQ 4.4, PsyQ 4.5, `/tmp/sony-tool.SkoCQW`,
 *     `tools/psyq_lib/`, or `tools/psyq_real/` distributions, and shipped
 *     `CHCLRPAD.OBJ` embeds no `rec 28` source-filename record.
 *   - Release verification: `LIBAPI.LIB.json` signatures for PsyQ `4.10`-`4.70`
 *     all match TM3 retail (`4.00` does not); shipped `CHCLRPAD.OBJ` (`346 B`,
 *     SHA-256 83727a7c6671b499...) is identical across PsyQ 4.5,
 *     `tools/psyq_lib/libapi.lib`, and `tm3-psyq-source`.
 *   - Independently verified byte-exact (`104 / 104 B`, `0` diffs) via `cpp` +
 *     stock Sony `ASPSX 2.77` (`-G0` and `-G8`) + Sony `PSYLINK.EXE`, and
 *     linked cleanly under `mipsel-linux-gnu-as`:
 *       _remove_ChgclrPAD @ 0x80056F3C (104 B)
 *   - External retail symbols resolved to preserve TM3's BSS and strict-C
 *     callers (`src/init_80056b48.c`, `src/init_80056bd8.c`) untouched:
 *       store                -> D_800D6858    (0x800D6858; .lcomm store, 16)
 *       EnterCriticalSection -> func_80056AFC (0x80056AFC)
 *       ExitCriticalSection  -> func_80056B0C (0x80056B0C)
 *       FlushCache           -> func_80056F2C (0x80056F2C)
 *
 * Neighboring `asm/47738.s` (`0x80056F38`, `4 B`), `FlushCache` (`0x80056F2C`),
 * `asm/477A4.s` (`0x80056FA4`, `8 B`), and `InitCARD2` (`0x80056FAC`) remain
 * untouched. Earns zero strict assembly-free C credit.
 */
.include "macro.inc"

.set noreorder
.set noat

.set store, D_800D6858

.section .text, "ax"

glabel _remove_ChgclrPAD
alabel func_80056F3C
    .set    at
    sw      $31, store
    .set    noat
    jal     func_80056AFC           /* EnterCriticalSection */
     nop
    addiu   $9, $0, 87
    addiu   $10, $0, 176
    jalr    $10
     nop
    addiu   $10, $0, 9
    lw      $2, 364($2)
    nop
    addi    $3, $2, 1580
1:
    sw      $0, 0($3)
    addiu   $3, $3, 4
    addiu   $10, $10, -1
    bne     $10, $0, 1b
     nop
    jal     func_80056F2C           /* FlushCache */
     nop
    jal     func_80056B0C           /* ExitCriticalSection */
     nop
    lw      $31, store
    nop
    jr      $31
     nop
endlabel _remove_ChgclrPAD
