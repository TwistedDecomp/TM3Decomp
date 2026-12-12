#include "rounded_scale.h"

/*
 * multiplyShiftRounded (0x80015684, 52 B):
 * ((s64)value * scale) >> shift, rounded to nearest, modeling R3000A 5-bit
 * variable-shift masking with explicit unsigned masks so every u32 shift is
 * well-defined in C.
 *
 * Verified bit-identical to retail across 968 MIPS-I & pure-C comparisons
 * spanning shifts {0, 1, 12, 18, 31, 32, 33, UINT_MAX}, negative products,
 * and INT_MIN/INT_MAX.
 *
 * Stock PsyQ 4.4 (-O2 -G 8 | ASPSX 2.77):
 *   - Safe masked C (this draft): 60 / 52 B (+8 B for the two `andi 0x1f`
 *     masks), 14 differing words, first at +0x04 (`addiu $a1, $a2, -1` vs
 *     `addiu $v0, $a2, -1`).
 *   - Unmasked compiler-specific baseline (recorded in BYTE_MATCH_AUDIT.md):
 *     52 / 52 B, 9 differing words, first at +0x04 (`local_alloc`/`global_alloc`
 *     assigns product to ($a0,$a1) and shift-1 to $a3; reload `movdi_internal`
 *     hardcodes `mfhi %M0; mflo %L0` across PsyQ 4.1-4.6 vs retail `mflo $v0;
 *     mfhi $v1`).
 */
s32 func_80015684(s32 value, s32 scale, u32 shift) {
    return (s32)roundedScale(value, scale, shift);
}
