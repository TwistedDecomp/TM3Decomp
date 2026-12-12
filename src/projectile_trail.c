#include "psyq_memory.h"
#include "vehicle_projectile.h"
#include "tile_map.h"

extern void drawGouraudQuad(MapVertex *, const u32 *, u32 *, u8 **, s32, u8 *, s32);

#define COPY_TRAIL_POINT(corner, point) { \
    (corner).x = (point).x; \
    (corner).y = (point).y; \
    (corner).z = (point).z; \
}

void drawProjectileTrail(VehicleEffect *effect, u32 *orderingTable, u8 **cursor, u8 *limit) {
    MapVertex left[4], right[4];
    u32 colors[4], colorStep;
    s32 i, segment;

    memset(colors, 0, sizeof(colors));
    i = effect->trailIndex + 1;
    if (i >= effect->trailCount)
        i = 0;
    colorStep = (effect->blueStep << 16) | (effect->greenStep << 8) | effect->redStep;
    for (segment = 0; segment < effect->trailCount - 1; segment++) {
        COPY_TRAIL_POINT(left[0], effect->left[i]);
        COPY_TRAIL_POINT(left[2], effect->top[i]);
        COPY_TRAIL_POINT(right[0], effect->top[i]);
        COPY_TRAIL_POINT(right[2], effect->right[i]);
        if (++i >= effect->trailCount)
            i = 0;
        COPY_TRAIL_POINT(left[1], effect->left[i]);
        COPY_TRAIL_POINT(left[3], effect->top[i]);
        COPY_TRAIL_POINT(right[1], effect->top[i]);
        COPY_TRAIL_POINT(right[3], effect->right[i]);
        colors[1] += colorStep;
        colors[3] = colors[1];
        drawGouraudQuad(right, colors, orderingTable, cursor, 1, limit, 0x40);
        drawGouraudQuad(left, colors, orderingTable, cursor, 1, limit, 0x40);
        colors[0] += colorStep;
        colors[2] = colors[0];
    }
}
