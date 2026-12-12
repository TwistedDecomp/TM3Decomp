#ifndef TM3_VECTOR_NORMALIZE_H
#define TM3_VECTOR_NORMALIZE_H

/*
 * Family-level reconstruction for TM3's vector-normalization unit
 * (0x8001E430-0x8001E54C, 284 B total across 5 existing inventory labels):
 *
 *   1. func_8001E430 (0x8001E430, 20 B, 21 external callers; 1 reads $v0 via
 *      SquareRoot0(func_8001E430(...)) in src/player_camera_update.c:170):
 *      VectorNormalS analog — lw $t0..$t2, 0/4/8($a0); j func_8001E47C; nop.
 *   2. func_8001E444 (0x8001E444, 44 B, 12 external callers, 0 read $v0):
 *      VectorNormal analog — lw $t0..$t2, 0/4/8($a0); addu $a3,$ra,$zero;
 *      jal func_8001E49C; nop; sw $t0..$t2, 0/4/8($a1); jr $a3; nop.
 *   3. func_8001E470 (0x8001E470, 12 B, 35 external callers, 0 read $v0):
 *      VectorNormalSS analog — lh $t0..$t2, 0/2/4($a0); falls straight
 *      through into func_8001E47C (no branch or return instruction).
 *   4. func_8001E47C (0x8001E47C, 32 B, 0 external callers; reached only via
 *      `j func_8001E47C` from func_8001E430 and fallthrough from func_8001E470):
 *      shared short-output tail — addu $a3,$ra,$zero; jal func_8001E49C; nop;
 *      sh $t0..$t2, 0/2/4($a1); jr $a3; nop.
 *   5. func_8001E49C (0x8001E49C, 176 B, 0 external callers; reached only via
 *      `jal func_8001E49C` from func_8001E444 and func_8001E47C):
 *      internal non-ABI GTE normalization core.
 *        - Inputs:  $t0, $t1, $t2 = (x, y, z); $a1 (out ptr) & $a3 (caller $ra)
 *                   preserved across the call.
 *        - Outputs: $v0 = wrapped u32 (x*x + y*y + z*z) via MAC1+MAC2+MAC3;
 *                   $t0, $t1, $t2 = Q12 normalized components (x', y', z').
 *        - Clobbers: $t3..$t6, $v1, GTE $8..$11, $25..$27, $30, $31.
 *
 * Provenance (Sony PsyQ LIBGTE::MSC02.OBJ & TM1 0x8015C120-0x8015C24C):
 *   - D_8007DD58 (384 B, 192 s16 entries 0x1000..0x804) is 384/384 B identical
 *     to Sony's LIBGTE.LIB InvSquareRoot/VectorNormal reciprocal-sqrt table
 *     (tools/psyq_lib/libgte.lib+0x29d9, TM1 0x801848bc).
 *   - Compared with Sony LIBGTE::MSC02.OBJ (VectorNormalS/VectorNormal/
 *     VectorNormalSS + vnorm, 300 B in TM1 0x8015C120 / PsyQ 3.5-4.7),
 *     this 284 B unit shares the exact 384 B lookup table D_8007DD58 and the
 *     same 3-wrapper + shared-short-tail + internal-core layout, while
 *     incorporating assembly-level differences not found in checked PsyQ
 *     2.60-4.70 LIBGTE.LIB releases:
 *       * Handles x*x+y*y+z*z >= 0x80000000 without signed overflow/LZCS
 *         sign-bit counting: uses `addu` instead of trapping `add`, guards
 *         `mfc2 $v1,$31` with `bltz $v0` (forcing $v1=0), and uses unsigned
 *         `srlv` instead of `srav`.
 *       * Clamps zero-vector table index (`v0 == 0` -> `$t4 = -64`) via
 *         `bgez $t4` to index 0 (`D_8007DD58[0] = 0x1000`).
 *       * Tighter instruction scheduling/encoding: `jr $a3` directly,
 *         `andi $v1,0xFFFE`, `neg $t3`, 2 NOPs before `sqr 0` (matching
 *         INLINE_A.H `nSQR 0`), interleaved `addiu/sub` in the
 *         `mtc2 $t5,$8 -> gpf 0` hazard, and `srav $t2` in the `jr $ra`
 *         delay slot. Retains trapping `addi`/`neg`/`sub` (not emitted by C).
 *   - No checked PsyQ 2.60-4.70 LIBGTE.LIB release ships this variant; its
 *     original authorship and source form remain unconfirmed, so all 5
 *     addresses remain linked from disassembly (`asm/`).
 */

#include "common.h"
#include "gte_macros.h"
#include "transform_basis.h"
#include "gte_square.h"

extern const s16 D_8007DD58[192];

/*
 * Executes the same GTE sequence as internal core func_8001E49C (0x8001E49C):
 * mtc2 IR1..3 (sign-extending low 16 bits) -> sqr 0 -> MAC1..3 sum -> LZCS/LZCR
 * (forcing lz=0 when sqlen >= 0x80000000) -> D_8007DD58 reciprocal-sqrt table
 * lookup -> reload IR1..3 and IR0=scale -> gpf 0 -> MAC1..3 >> (((31-lz)>>1)&31).
 */
static inline u32 normalizeComponents(s32 x, s32 y, s32 z, TransformVector *out) {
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
    out->x = rx >> shiftOut;
    out->y = ry >> shiftOut;
    out->z = rz >> shiftOut;
    return sqlen;
}

#endif
