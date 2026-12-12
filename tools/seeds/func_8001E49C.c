/*
 * Draft for func_8001E49C (0x8001E49C, 176 B) — internal non-ABI GTE
 * normalization core of TM3's vector-normalization family (0x8001E430-0x8001E54C).
 *
 * Retail control flow & register convention (asm/func_8001E49C.s):
 *   Zero external callers; called exclusively via `jal func_8001E49C` from
 *   func_8001E444 (VectorNormal analog) and func_8001E47C (shared short-output
 *   tail for func_8001E430 / func_8001E470).
 *     - Inputs:   $t0, $t1, $t2 = (x, y, z) (low signed 16 bits used by GTE).
 *     - Preserved: $a1 (output pointer) and $a3 (outer caller return address).
 *     - Outputs:  $v0 = wrapped u32 (x*x + y*y + z*z); $t0..$t2 = Q12 unit vec.
 *     - Lookup table: D_8007DD58 (384 B, 192 s16 entries, 384/384 B identical
 *       to Sony LIBGTE.LIB InvSquareRoot/VectorNormal table).
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8):
 *   212 B draft vs 176 B retail: 52 differing words, first at +0x00
 *   (C ABI uses $a0..$a3 instead of retail's internal $t0..$t2 register
 *   convention and cannot emit retail's trapping `addi`/`neg`/`sub` insns).
 */
#include "common.h"
#include "gte_macros.h"

extern const s16 D_8007DD58[192];

s32 func_8001E49C(s32 x, s32 y, s32 z, s32 *out) {
    s32 sq0, sq1, sq2;
    u32 sqlen;
    s32 lz;
    s32 shift;
    s32 index;
    s32 scale;
    s32 shiftOut;
    s32 rx, ry, rz;

    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_sqr0();
    gte_stmac1(sq0);
    gte_stmac2(sq1);
    gte_stmac3(sq2);
    sqlen = (u32)sq0 + (u32)sq1 + (u32)sq2;
    gte_ldlzcs(sqlen);
    if ((s32)sqlen < 0) {
        lz = 0;
    } else {
        gte_stlzcr(lz);
    }
    lz &= 0xFFFE;
    shift = lz - 24;
    if (shift >= 0) {
        index = (s32)(sqlen << shift);
    } else {
        index = (s32)(sqlen >> (-shift));
    }
    index -= 64;
    if (index < 0) {
        index = 0;
    }
    scale = D_8007DD58[index];
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_lddp(scale);
    shiftOut = ((31 - lz) >> 1) & 31;
    gte_gpf0();
    gte_stmac1(rx);
    gte_stmac2(ry);
    gte_stmac3(rz);
    out[0] = rx >> shiftOut;
    out[1] = ry >> shiftOut;
    out[2] = rz >> shiftOut;
    return (s32)sqlen;
}
