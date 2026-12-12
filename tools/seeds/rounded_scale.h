#ifndef TM3_ROUNDED_SCALE_H
#define TM3_ROUNDED_SCALE_H

#include "common.h"

/*
 * Shared component kernel for the eight rounded vector-scaling routines in
 * asm/4F7C.s (addScaledVec16To16..scaleVec32To32, 0x8001477C..0x80014C04),
 * matching the scalar kernel multiplyShiftRounded (0x80015684).
 *
 * Uses unsigned arithmetic and explicit 5-bit masks so both variable shifts
 * are well-defined in C for every u32 shift (including 0, 32, 33, UINT_MAX)
 * while faithfully modeling R3000A srlv/sllv hardware masking. Verified across
 * 7,680 MIPS-I machine-code comparisons (disjoint, out==vector, +/-4 and +/-2
 * overlaps, negative products, extremes, and shifts outside 1..32).
 *
 * Stock PsyQ 4.4 (-O2 -G 8 | ASPSX 2.77):
 *   - Safe masked C (this draft):
 *       Accumulate (1477C/1482C/148DC/1498C): 184 / 176 B (+8 B), 43w (s16 in) / 45w (s32 in).
 *       Replace    (14A3C/14AD4/14B6C/14C04): 164 / 152 B (+12 B), 38w (s16 in) / 40w (s32 in).
 *   - Unmasked compiler-specific evidence (recorded in BYTE_MATCH_AUDIT.md):
 *       Accumulate: 180 / 176 B (+4 B), 42w / 44w; Replace: 156 / 152 B (+4 B), 36w / 38w.
 *   - Backend blockers: cc1psx 4.1-4.6 movdi_internal hardcodes `mfhi %M0;
 *     mflo %L0` on an even DImode pair, whereas retail emits `mflo` before
 *     `mfhi` in all 24 pairs (including odd/even `mflo $t3; mfhi $t4` in all 4
 *     accumulate variants) and pipelines `mult` exactly 2 instructions after
 *     `mfhi` (R3000A hazard).
 */
static inline u32 roundedScale(s32 value, s32 scale, u32 shift) {
    union {
        s64 product;
        struct { u32 low, high; } words;
    } value64;
    u32 low, high;
    u32 lowShift = (shift - 1u) & 31u;
    u32 highShift = (32u - shift) & 31u;

    value64.product = (s64)value * scale;
    low = value64.words.low >> lowShift;
    high = value64.words.high << highShift;
    return ((low >> 1) | high) + (low & 1u);
}

#endif
