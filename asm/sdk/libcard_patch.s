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
 * Community-reconstructed SDK assembly for LIBCARD.LIB PATCH (`patch.s`),
 * verified byte-exact against shipped Sony `LIBCARD.LIB::PATCH` and TM3 retail.
 *
 * Provenance:
 *   - Documented community reconstruction: `sozud/psy-q-decomp` (MIT License,
 *     commit `a3f7da2fa389e904d2a5b67e70cdbb68ca549310`), `src/card/gnu/patch.s`
 *     (`LIBCARD.LIB PATCH: 4.1 4.3 4.4 4.6`, SHA-256
 *     00b91f863f0789b959c008b9ed49fd9b46692d131b76b0eef8be77a8ccf5c4a5).
 *     Not a vendor-distributed source file; no vendor source for `PATCH` was
 *     found in the searched PsyQ 4.4, PsyQ 4.5, `/tmp/sony-tool.SkoCQW`,
 *     `tools/psyq_lib/`, or `tools/psyq_real/` distributions, and shipped
 *     `PATCH.OBJ` (`1,052 B`, SHA-256 `176617a0...`) embeds no `rec 28`
 *     source-filename record.
 *   - Independently verified byte-exact (464 / 464 bytes, 0 diffs across all six
 *     functions and the trailing alignment `nop` at 0x80057070) under both:
 *       1. `cpp` + stock Sony `ASPSX 2.77 -G8` + Sony `PSYLINK.EXE`
 *       2. `mipsel-linux-gnu-as -EL -mips1 -march=r3000 -mtune=r3000 -G8`
 *   - Covers `[0x80056FDC, 0x800571AC)`:
 *       _patch_wait         @ 0x80056FDC ( 44 B)
 *       _check_dsr          @ 0x80057008 ( 68 B)
 *       _dsr_start/_wait_start @ 0x8005704C (40 B incl. trailing nop @ 0x80057070)
 *       _patch_card         @ 0x80057074 (148 B)
 *       _patch_card2        @ 0x80057108 (112 B)
 *       _copy_memcard_patch @ 0x80057178 ( 52 B)
 *   - External retail symbols resolved to preserve TM3's BSS and strict-C caller
 *     layout without modifying `src/init_80056a2c.c`:
 *       store                -> D_800D6868 (0x800D6868)
 *       EnterCriticalSection -> func_80056AFC (0x80056AFC)
 *       FlushCache           -> func_80056F2C (0x80056F2C)
 *
 * Neighboring `StopCARD2` (`0x80056FCC`, `asm/stop_card.s`) and `_ExitCard`
 * (`0x800571AC`, `asm/func_800571AC.s`) remain untouched.
 * Earns zero strict assembly-free C credit.
 */
.include "macro.inc"

.set noreorder
.set noat

.section .text, "ax"

glabel _patch_wait
_patch_wait_start:
    lhu     $15, 10($3)
    lui     $8, 0
    or      $24, $15, $2
    ori     $25, $24, 0x12
    sh      $25, 10($3)
_patch_wait_end:
    addiu   $8, $0, 40
1:
    addiu   $8, $8, -1
    bne     $8, $0, 1b
     nop
    jr      $31
     nop
endlabel _patch_wait

glabel _check_dsr
    lw      $2, 4212($3)
    nop
    andi    $2, $2, 0x80
    beq     $2, $0, 3f
     nop
2:
    lw      $2, 4164($3)
    nop
    andi    $2, $2, 0x80
    bne     $2, $0, 2b
     nop
    lw      $2, 0xdffc
    nop
    jr      $2
     nop
3:
    jr      $31
     nop
_check_dsr_end:
endlabel _check_dsr

glabel _dsr_start
    lui     $2, 0xa001              /* 0xa000dfac */
    addiu   $2, $2, -8276
    jr      $2
     nop
    nop
_dsr_end:
endlabel _dsr_start

glabel _wait_start
    lui     $8, 0xa001              /* 0xa000df80 */
    addiu   $8, $8, -8320
    jalr    $8
     nop
    nop
_wait_end:
endlabel _wait_start

glabel _patch_card
alabel func_80057074
    .set    at
    sw      $31, D_800D6868
    .set    noat
    jal     func_80056AFC           /* EnterCriticalSection */
     nop
    addiu   $9, $0, 86
    addiu   $10, $0, 176
    jalr    $10
     nop
    lw      $2, 24($2)
    nop
    lw      $3, 112($2)
    nop
    andi    $9, $3, 0xffff
    sll     $9, $9, 16
    lw      $3, 116($2)
    nop
    andi    $10, $3, 0xffff
    addu    $3, $9, $10
    addiu   $2, $3, 40
    la      $10, _dsr_start
    la      $9, _dsr_end
1:
    lw      $3, 0($10)
    nop
    sw      $3, 0($2)
    addiu   $10, $10, 4
    bne     $10, $9, 1b
     addiu  $2, $2, 4
    lui     $1, 1
    jal     func_80056F2C           /* FlushCache */
     sw     $2, -8196($1)
    lw      $31, D_800D6868
    nop
    jr      $31
     nop
endlabel _patch_card

glabel _patch_card2
alabel func_80057108
    .set    at
    sw      $31, D_800D6868
    .set    noat
    jal     func_80056AFC           /* EnterCriticalSection */
     nop
    addiu   $9, $0, 87
    addiu   $10, $0, 176
    jalr    $10
     nop
    lw      $2, 364($2)
    nop
    lw      $3, 2504($2)
    la      $10, _wait_start
    la      $9, _wait_end
1:
    lw      $8, 0($10)
    nop
    sw      $8, 2504($2)
    addiu   $10, $10, 4
    bne     $10, $9, 1b
     addiu  $2, $2, 4
    jal     func_80056F2C           /* FlushCache */
     nop
    lw      $31, D_800D6868
    nop
    jr      $31
     nop
endlabel _patch_card2

glabel _copy_memcard_patch
    li      $2, 0xdf80
    la      $10, _patch_wait_start
    la      $9, _check_dsr_end
1:
    lw      $3, 0($10)
    nop
    sw      $3, 0($2)
    addiu   $10, $10, 4
    bne     $10, $9, 1b
     addiu  $2, $2, 4
    jr      $31
     nop
endlabel _copy_memcard_patch
