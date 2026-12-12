/*
 * Draft for func_800140C8 (96 B, Q12 scale-and-add SVECTOR onto s16[3] via
 * GTE gpl 1: out[i] = base[i] + (((s32)(s16)scale * vec[i]) >> 12)).
 *
 * Callers (8 binary sites across src/map_strip_update.c,
 * src/animated_effect_update.c, src/traveling_quad_update.c,
 * src/compute_vehicle_forward_effect_step.c, src/entity_render.c, etc.) pass
 * (s16 *out, s32 scale, const s16 *vec, const s16 *base) and discard $v0;
 * retail returns out via `jr $ra; addu $v0, $a0, $zero`.
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8):
 *   96 B draft vs 96 B retail: 2 / 24 exact instructions, 40 / 96 identical
 *   bytes, 22 differing words, first at +0x00 (hoists `move $v0, $a0`, uses
 *   compiler scratch regs instead of $t0..$t5, and puts `sh` in `jr $ra` delay
 *   slot). Consistent with INLINE_A.H (`nGPL 1`) assembly; no LIBGTE or TM1
 *   match; no macro exception warranted.
 */
#include "common.h"
#include "gte_macros.h"

s16 *func_800140C8(s16 *out, s32 scale, const s16 *vec, const s16 *base) {
    s32 vx, vy, vz;
    s32 bx, by, bz;
    s32 rx, ry, rz;

    gte_lddp(scale);
    vx = vec[0];
    vy = vec[1];
    vz = vec[2];
    bx = base[0];
    by = base[1];
    bz = base[2];
    gte_ldir1(vx);
    gte_ldir2(vy);
    gte_ldir3(vz);
    gte_ldmac1(bx);
    gte_ldmac2(by);
    gte_ldmac3(bz);
    gte_gpl12();
    gte_stlvnl0(rx);
    gte_stlvnl1(ry);
    gte_stlvnl2(rz);
    out[0] = rx;
    out[1] = ry;
    out[2] = rz;
    return out;
}
