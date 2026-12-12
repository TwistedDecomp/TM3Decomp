/*
 * Draft for func_80013F20 (88 B, unshifted 3D cross product of SVECTORs via GTE op 0).
 *
 * Callers: 0 binary call sites in SCUS_942.49 (unused unshifted companion to
 * func_80013EC8). Identical to func_80013EC8 except `op 0` instead of `op 1`.
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8):
 *   88 B draft vs 88 B retail: 22 / 22 exact opcodes and immediates, 4 / 22
 *   exact instructions, 70 / 88 identical bytes, 18 differing words, first at
 *   +0x00 (compiler $v0/$v1/$a0/$a3/$t0/$a1 vs retail $t0..$t5).
 *
 * PsyQ header / LIBGTE / TM1 evidence:
 *   Same as func_80013EC8; LIBGTE OuterProduct0 (TM3 0x8005C008, TM1
 *   0x8015D7E0) operates on 32-bit VECTORs and saves/restores R11/R22/R33.
 *   Consistent with INLINE_A.H (`nOP 0`) assembly; no macro exception warranted.
 */
#include "common.h"
#include "gte_macros.h"

void func_80013F20(const s16 *a, const s16 *b, s16 *out) {
    s32 ax = a[0], ay = a[1], az = a[2];
    s32 bx = b[0], by = b[1], bz = b[2];
    s32 rx, ry, rz;

    gte_ldR11R12(ax);
    gte_ldR22R23(ay);
    gte_ldR33(az);
    gte_ldir1(bx);
    gte_ldir2(by);
    gte_ldir3(bz);
    gte_op0();
    gte_stlvnl0(rx);
    gte_stlvnl1(ry);
    gte_stlvnl2(rz);
    out[0] = rx;
    out[1] = ry;
    out[2] = rz;
}
