#ifndef TM3_MAP_QUAD_H
#define TM3_MAP_QUAD_H

#include "tile_map.h"

typedef struct MapQuad {
    struct MapQuad *next;
    MapVertex corners[4];
    u8 topShade, bottomShade, variant;
} MapQuad;

void setWheelTrailEdge(MapVertex *first, MapVertex *second, const s32 *position,
                   const s16 *axis, s32 width);
void setWheelTrailStartEdge(MapQuad *quad, const s32 *position, const s16 *axis, s32 width);
void setWheelTrailEndEdge(MapQuad *quad, const s32 *position, const s16 *axis, s32 width);

#endif
