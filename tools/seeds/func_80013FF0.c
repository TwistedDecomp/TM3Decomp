/*
 * Draft for func_80013FF0 (72 B, Q12 scale SVECTOR into SVECTOR via GTE gpf 1).
 *
 * Callers (1 binary site: src/player_camera_update.c:251) pass
 * (s16 *out, s32 scale, const s16 *vec) and discard $v0; retail returns out
 * via `jr $ra; addu $v0, $a0, $zero`. 16-bit output sibling of func_80013FB4.
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8):
 *   72 B draft vs 72 B retail: 2 / 18 exact instructions, 29 / 72 identical
 *   bytes, 16 differing words, first at +0x00 (hoists `move $v0, $a0`, uses
 *   $v1/$a0/$a2 instead of $t0..$t2, and puts `sh` in `jr $ra` delay slot).
 *   Consistent with INLINE_A.H (`nGPF 1`) assembly; no LIBGTE or TM1 match;
 *   no macro exception warranted.
 */
#include "common.h"
#include "gte_macros.h"

s16 *func_80013FF0(s16 *out, s32 scale, const s16 *vec) {
    s32 x = vec[0], y = vec[1], z = vec[2];
    s32 rx, ry, rz;

    gte_lddp(scale);
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_gpf12();
    gte_stlvnl0(rx);
    gte_stlvnl1(ry);
    gte_stlvnl2(rz);
    out[0] = rx;
    out[1] = ry;
    out[2] = rz;
    return out;
}
