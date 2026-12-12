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
 * Community-reconstructed SDK assembly for LIBCARD.LIB END (`end.s`),
 * verified byte-exact against shipped Sony `LIBCARD.LIB::END` and TM3 retail.
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp` (MIT License,
 *     commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`), `src/card/gnu/end.s`
 *     (`LIBCARD.LIB END: 4.1`, SHA-256
 *     92111a31ad6a4951ed3f8f87377de1a26dce8ad590df54c1382d643d8d6397cf).
 *     Not a vendor-distributed source file; no vendor source for `END` was
 *     found in the searched PsyQ 4.4, PsyQ 4.5, `/tmp/sony-tool.SkoCQW`,
 *     `tools/psyq_lib/`, or `tools/psyq_real/` distributions, and shipped
 *     `END.OBJ` embeds no `rec 28` source-filename record.
 *   - Release verification: `LIBCARD.LIB.json` signatures for PsyQ `4.10`-`4.70`
 *     all match TM3 retail (`3.610`-`4.00` do not); shipped `END.OBJ` (`406 B`,
 *     SHA-256 69d7b5ee661ae9f7...) is identical across PsyQ 4.5 and
 *     `tools/psyq_lib/libcard.lib`.
 *   - Independently verified byte-exact (`124 / 124 B`, `0` diffs) via `cpp` +
 *     stock Sony `ASPSX 2.77` (`-G0` and `-G8`) + Sony `PSYLINK.EXE`, and
 *     linked cleanly under `mipsel-linux-gnu-as`:
 *       _ExitCard   @ 0x800571AC (112 B executable body)
 *       _clr_vector @ 0x8005721C ( 12 B three-nop BIOS vector patch payload)
 *   - External retail symbols resolved to preserve TM3's BSS and strict-C
 *     caller (`src/wrap_80056ad0.c`) untouched:
 *       store                -> D_800D6878    (0x800D6878; .lcomm store, 16)
 *       EnterCriticalSection -> func_80056AFC (0x80056AFC)
 *       ExitCriticalSection  -> func_80056B0C (0x80056B0C)
 *       FlushCache           -> func_80056F2C (0x80056F2C)
 *
 * Neighboring `asm/sdk/libcard_patch.s` (`0x80056FDC..0x800571AC`),
 * `asm/47A28.s` (`0x80057228`, `4 B` trailing alignment nop), and strict-C
 * `src/dispatch_8005722c.c` (`LoadTPage`, `0x8005722C`) remain untouched.
 * Earns zero strict assembly-free C credit.
 */
.include "macro.inc"

.set noreorder
.set noat

.set store, D_800D6878

.section .text, "ax"

glabel _ExitCard
alabel func_800571AC
    .set    at
    sw      $31, store
    .set    noat
    jal     func_80056AFC           /* EnterCriticalSection */
     nop
    addiu   $9, $0, 86
    addiu   $10, $0, 176
    jalr    $10
     nop
    lw      $2, 24($2)
    la      $10, _clr_vector
    la      $9, _c_vend
1:
    lw      $3, 0($10)
    nop
    sw      $3, 112($2)
    addiu   $10, $10, 4
    bne     $10, $9, 1b
     addiu  $2, $2, 4
    jal     func_80056F2C           /* FlushCache */
     nop
    jal     func_80056B0C           /* ExitCriticalSection */
     nop
    lw      $31, store
    nop
    jr      $31
     nop
_clr_vector:
    nop
    nop
    nop
_c_vend:
endlabel _ExitCard
