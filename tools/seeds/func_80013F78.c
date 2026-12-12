/*
 * Draft for func_80013F78 (60 B, scale short 3D vector into s32[3] via GTE gpf 0).
 *
 * Callers (7 sites: vehicle_contact_acceleration, projectile_init, func_8002E67C,
 * ring_contact_damage, ground_contact_impulse x2, func_8004B730) pass
 * (s32 *out, s32 scale, const s16 *vec) and ignore $v0; retail explicitly returns
 * out via `jr $ra; addu $v0, $a0, $zero`. Although `scale` is passed as 32-bit,
 * `mtc2 $a1, $8` loads GTE IR0, so `gpf 0` multiplies by its signed low 16 bits:
 * `out[i] = (s32)(s16)scale * vec[i]` (preserved via `gte_lddp(scale)`).
 * Verified 6/6 PASS via MIPS-I + GTE differential check against retail including
 * `applyGroundContactImpulse`'s `distance <= 1` + `func_80048170(12)` boundary
 * (`strength = 4 * 0x2000 = 0x8000 -> IR0 = -32768`, inverting the impulse sign),
 * `0xFFFF -> -1`, and `0x10000 -> 0`; all 6 caller TUs now agree on `s32 scale`.
 *
 * Status under stock PsyQ 4.4 CC1PSX.EXE (-O2 -G 8) + ASPSX 2.77 (-G8):
 *   64 B draft vs 60 B retail: 1 / 15 exact instructions at retail offsets,
 *   23 / 60 identical individual bytes at retail offsets, 15 differing words,
 *   first at +0x00:
 *     retail: lh $t0, 0($a2); ...; swc2 $25..$27, ($a0); jr $ra; addu $v0, $a0, $zero
 *     cc1psx: move $v0, $a0; lh $v1, 0($a2); lh $a0, 2($a2); lh $a2, 4($a2); ...; jr $ra; nop
 *   (Omitting the return value yields 60 B with 8 / 15 exact instructions, 7 differing
 *   words, first at +0x00, still allocating $v0/$v1/$a2 instead of $t0/$t1/$t2 and
 *   `nop` in the delay slot.)
 *
 * PsyQ header / libgte evidence:
 *   PsyQ 4.4/4.5/4.6 INLINE_C.H gte_gpf0() (`nop; nop; .word 0x000012ff`) and
 *   gte_stlvnl() match the gpf 0 / swc2 tail (ASPSX 2.77 also inserts the two
 *   hazard NOPs for `cop2 0x190003d`), but INLINE_C.H gte_ldsv() emits unsigned
 *   `lhu $12/$13/$14` + `mtc2 $12..$14` without interleaving `mtc2 $a1, $8`, and
 *   libgte.lib (2.60-4.70) has no 60 B gpf 0 helper. Classified as `coprocessor
 *   instructions` in docs/open_function_inventory.csv (original source form
 *   unconfirmed); no macro exception warranted on current evidence.
 */
#include "common.h"
#include "gte_macros.h"

s32 *func_80013F78(s32 *out, s32 scale, const s16 *vec) {
    s32 x = vec[0];
    s32 y = vec[1];
    s32 z = vec[2];

    gte_lddp(scale);
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_gpf0();
    gte_stlvnl(out);
    return out;
}
