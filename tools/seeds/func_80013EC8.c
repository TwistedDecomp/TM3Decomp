/*
 * Draft for func_80013EC8 (88 B, Q12 3D cross product of SVECTORs via GTE op 1).
 *
 * Callers (11 binary sites across src/set_player_view_direction.c, src/rotation_columns.c,
 * src/player_camera_update.c, src/wheel_friction_update.c, etc.) pass
 * (const s16 *a, const s16 *b, s16 *out) and read no return value ($v0 unused).
 * Computes (a x b) >> 12 into out[0..2] without saving/restoring GTE R11/R22/R33.
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8):
 *   88 B draft vs 88 B retail: 22 / 22 exact opcodes and immediates (including
 *   delay-slot `sh`), 4 / 22 exact instructions, 70 / 88 identical bytes,
 *   18 differing words, first at +0x00:
 *     retail: lh $t0..$t2, ($a0); lh $t3..$t5, ($a1); ctc2 $t0/$t1/$t2;
 *             mtc2 $t3/$t4/$t5; nop; nop; op 1; mfc2 $t0..$t2; sh $t0..$t2
 *     cc1psx: allocates $v0/$v1/$a0/$a3/$t0/$a1 and $v0/$v1/$a0 instead of
 *             retail's hand-written $t0..$t5 scratch registers.
 *
 * PsyQ header / LIBGTE / TM1 evidence:
 *   PsyQ 4.4/4.7 INLINE_C.H gte_ldopv1SV() interleaves `lh/ctc2` via hardcoded
 *   $12/$13/$14 ($t4..$t6) rather than batching six `lh $t0..$t5`. LIBGTE
 *   OuterProduct12 (TM3 0x8005BFB0, TM1 0x8015D788, 88 B) operates on 32-bit
 *   VECTORs, saves/restores R11/R22/R33, and uses 1 nop. Consistent with
 *   INLINE_A.H (`nOP 1`) hand-written assembly; no macro exception warranted.
 */
#include "common.h"
#include "gte_macros.h"

void func_80013EC8(const s16 *a, const s16 *b, s16 *out) {
    s32 ax = a[0], ay = a[1], az = a[2];
    s32 bx = b[0], by = b[1], bz = b[2];
    s32 rx, ry, rz;

    gte_ldR11R12(ax);
    gte_ldR22R23(ay);
    gte_ldR33(az);
    gte_ldir1(bx);
    gte_ldir2(by);
    gte_ldir3(bz);
    gte_op12();
    gte_stlvnl0(rx);
    gte_stlvnl1(ry);
    gte_stlvnl2(rz);
    out[0] = rx;
    out[1] = ry;
    out[2] = rz;
}
