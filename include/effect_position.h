#ifndef TM3_EFFECT_POSITION_H
#define TM3_EFFECT_POSITION_H

#include "common.h"

typedef struct {
    s16 x, y, z;
} EffectPosition;

typedef struct {
    EffectPosition position;
    s16 pad;
} EffectOffset;

static inline void setEffectPosition(EffectPosition *out, s32 x, s32 y, s32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void addEffectPosition(EffectPosition *position, const EffectPosition *delta) {
    s32 x = position->x;
    s32 y = position->y;
    s32 z = position->z;
    s32 deltaX = delta->x;
    s32 deltaY = delta->y;
    s32 deltaZ = delta->z;

    x += deltaX;
    y += deltaY;
    z += deltaZ;
    position->x = x;
    position->y = y;
    position->z = z;
}

void rotateDirectionXZ(EffectPosition *direction, s32 angle);

#endif
