#ifndef TM3_AXIS_ROTATION_H
#define TM3_AXIS_ROTATION_H

#include "effect_matrix.h"

/*
 * PsyQ rcossin_tbl (4096 entries, 0..4095 = 0..360 deg, 1024 = +90 deg):
 * low halfword = signed Q12 sine, high halfword = signed Q12 cosine.
 */
extern const u32 D_80081C60[4096];

static inline u32 rotationComponents(s32 angle) {
    u32 magnitude = angle < 0 ? 0u - (u32)angle : (u32)angle;
    u32 pair = D_80081C60[magnitude & 4095];
    if (angle < 0)
        pair = (pair & 0xFFFF0000) | (u16)-(s16)pair;
    return pair;
}

/*
 * Well-defined branchless lookup mirroring retail's arithmetic-sign-mask path
 * without signed overflow UB (on INT_MIN, unsigned wrap yields index 0 ->
 * sin = 0, cos = 4096, whereas retail's trapping `add` raises MIPS-I Ov).
 */
static inline u32 rotationSignMask(s32 angle) {
    return (u32)(angle >> 31);
}

static inline u32 rotationPairAbs(s32 angle, u32 mask) {
    u32 magnitude = ((u32)angle + mask) ^ mask;
    return D_80081C60[magnitude & 0xFFF];
}

static inline s32 rotationSignedSin(u32 pair, u32 mask) {
    u32 magSin = (u32)(s32)(s16)pair;
    return (s32)((magSin + mask) ^ mask);
}

#endif
