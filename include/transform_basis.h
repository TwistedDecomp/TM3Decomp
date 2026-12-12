#ifndef TRANSFORM_BASIS_H
#define TRANSFORM_BASIS_H

#include "common.h"

typedef struct {
    s32 x, y, z;
} TransformVector;

typedef struct {
    s16 x, y, z, pad;
} TransformAxis;

typedef struct {
    TransformAxis right, up, forward;
    u8 field18[0x18];
    TransformVector position;
} Transform;

/* Snapshot all components before storing the displacement. */
#define POSITION_DELTA(dest, current, previous) { \
    __typeof__(current) first = (current); \
    __typeof__(previous) second = (previous); \
    __typeof__(dest) out = (dest); \
    s32 x = first->x; \
    s32 y = first->y; \
    s32 z = first->z; \
    s32 dx = second->x; \
    s32 dy = second->y; \
    s32 dz = second->z; \
    x = (u32)x - dx; \
    y = (u32)y - dy; \
    z = (u32)z - dz; \
    out->x = x; \
    out->y = y; \
    out->z = z; \
}

#endif
