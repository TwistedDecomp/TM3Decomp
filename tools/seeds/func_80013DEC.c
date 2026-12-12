/*
 * Draft for func_80013DEC (52 B, rotate SVECTOR by current GTE RT matrix into
 * s16[3] via mvmva 1,0,0,3,0 and mfc2 $25..$27 + sh).
 *
 * Callers: 0 binary call sites and 0 pointer references in SCUS_942.49 (unused
 * 16-bit output companion to func_80013DC4). Reads unclamped MAC1..MAC3
 * ($25..$27) into $t0..$t2, stores the low 16 bits to output[0..2], and
 * explicitly returns output via `jr $ra; addu $v0, $a1, $zero`.
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8)
 * (identical across PsyQ 4.1-4.6):
 *   52 B draft vs 52 B retail: 2 / 13 exact instructions at retail offsets,
 *   20 / 52 identical individual bytes at retail offsets, 11 differing words,
 *   first at +0x00:
 *     retail: lwc2 $0/$1; nop; nop; mvmva 1,0,0,3,0; mfc2 $t0..$t2, $25..$27;
 *             sh $t0..$t2, 0/2/4($a1); jr $ra; addu $v0, $a1, $zero
 *     cc1psx: move $v0, $a1; lwc2 $0/$1; nop; nop; mvmva 1,0,0,3,0;
 *             mfc2 $v1/$a0/$a1, $25..$27; sh $v1,0($v0); sh $a0,2($v0);
 *             jr $ra; sh $a1,4($v0)
 *   (Omitting the return value yields 48 / 52 B with 5 / 13 exact instructions,
 *   37 / 52 bytes, 8 differing words, first at +0x14, allocating $v0/$v1/$a0
 *   instead of $t0/$t1/$t2.)
 *
 * PsyQ header / LIBGTE / TM1 evidence:
 *   PsyQ 4.4/4.7 INLINE_C.H gte_stsv() reads IR1..IR3 ($9..$11) into hardcoded
 *   $12/$13/$14 ($t4/$t5/$t6), whereas retail reads MAC1..MAC3 ($25..$27) into
 *   $t0/$t1/$t2 ($8/$9/$10). LIBGTE.LIB (2.60-4.70) ApplyMatrixSV (MTX_06.OBJ,
 *   96 B) loads the full 3x3 matrix, uses 1 nop, and reads IR1..IR3 ($9..$11);
 *   no 52 B helper exists in LIBGTE or TM1. Consistent with hand-written
 *   INLINE_A.H (`nMVMVA 1,0,0,3,0`) assembly; no macro exception is warranted.
 */
#include "common.h"
#include "gte_macros.h"

s16 *func_80013DEC(const s16 *input, s16 *output) {
    s32 x, y, z;

    gte_ldv0(input);
    gte_rtv0();
    gte_stlvnl0(x);
    gte_stlvnl1(y);
    gte_stlvnl2(z);
    output[0] = x;
    output[1] = y;
    output[2] = z;
    return output;
}
