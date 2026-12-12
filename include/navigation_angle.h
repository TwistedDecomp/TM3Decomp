#ifndef TM3_NAVIGATION_ANGLE_H
#define TM3_NAVIGATION_ANGLE_H

#include "common.h"

/* Nonnegative Q12 sine to angle, in units of 8192 per turn. */
extern const s16 navigationAsinAngles[4097];

static inline s32 clampNavigationCosine(s32 cosine) {
    if (cosine >= -4096) {
        if (cosine <= 4096)
            return cosine;
        return 4096;
    }
    return -4096;
}

static inline s32 navigationArcSine(s32 sine) {
    s32 clamped = sine < -4096 ? -4096 : sine > 4096 ? 4096 : sine;
    return clamped < 0 ? -navigationAsinAngles[-clamped] : navigationAsinAngles[clamped];
}

#endif
