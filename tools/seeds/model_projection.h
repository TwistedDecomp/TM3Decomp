#ifndef TM3_MODEL_PROJECTION_H
#define TM3_MODEL_PROJECTION_H

#include "common.h"

s32 func_8005C1AC(const void *v0, const void *v1, const void *v2,
                  s32 *s0, s32 *s1, s32 *s2, s32 *interpolation, s32 *flags);

static inline void projectModelVertices(const void *vertices, s32 count, s32 *screen) {
    const u8 *vertex = vertices;
    s32 interpolation, flags;

    for (; count > 0; count -= 3, vertex += 24, screen += 3)
        func_8005C1AC(vertex, vertex + 8, vertex + 16, screen, screen + 1, screen + 2,
                      &interpolation, &flags);
}

static inline s32 faceArea(s32 a, s32 b, s32 c) {
    s32 ax = (s16)a, bx = (s16)b, cx = (s16)c;
    s32 ay = a >> 16, by = b >> 16, cy = c >> 16;

    return (u32)(bx - ax) * (cy - ay) - (u32)(by - ay) * (cx - ax);
}

static inline void linkModelPacket(u32 *entry, u32 *packet, u32 words) {
    *packet = (words << 24) | (*entry & 0xFFFFFF);
    *entry = (u32)packet & 0xFFFFFF;
}

#endif
