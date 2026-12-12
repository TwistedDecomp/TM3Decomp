#ifndef TM3_OCTAGONAL_DISTANCE_H
#define TM3_OCTAGONAL_DISTANCE_H

#include "common.h"

s32 approximateDistance2D(s32 dx, s32 dy);
s32 approximateDistance3D(s32 x, s32 y, s32 z);

static inline s32 axisMagnitude(s32 delta) {
    s32 sign = delta >> 31;
    return (delta ^ sign) - sign;
}

static inline s32 octagonalDistance(s32 horizontal, s32 vertical) {
    s32 sum = horizontal + vertical;
    s32 difference = horizontal - vertical;
    s32 shorter = (difference & (difference >> 31)) + vertical;
    return sum - shorter / 2;
}

#endif
