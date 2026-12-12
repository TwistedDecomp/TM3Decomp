/*
 * Draft for func_80014038 (72 B, unshifted scale-and-add SVECTOR onto s32[3]
 * via GTE gpl 0: out[i] = base[i] + (s32)(s16)scale * vec[i]).
 *
 * Callers: 0 binary call sites in SCUS_942.49 (unused unshifted companion to
 * func_80014080). Retail returns out via `jr $ra; addu $v0, $a0, $zero`.
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8):
 *   76 B draft vs 72 B retail: 1 / 18 exact instructions, 27 / 72 identical
 *   bytes, 18 differing words, first at +0x00 (hoists `move $v0, $a0`, uses
 *   $v1/$a0/$a2 instead of $t0..$t2, and leaves `nop` in `jr $ra` delay slot).
 *   Consistent with INLINE_A.H (`nGPL 0`) assembly; no LIBGTE or TM1 match;
 *   no macro exception warranted.
 */
#include "common.h"
#include "gte_macros.h"

s32 *func_80014038(s32 *out, s32 scale, const s16 *vec, const s32 *base) {
    s32 x, y, z;

    gte_lddp(scale);
    x = vec[0];
    y = vec[1];
    z = vec[2];
    gte_ldlvnl(base);
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_gpl0();
    gte_stlvnl(out);
    return out;
}
