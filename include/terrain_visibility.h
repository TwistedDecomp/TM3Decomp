#ifndef TM3_TERRAIN_VISIBILITY_H
#define TM3_TERRAIN_VISIBILITY_H

#include "common.h"

typedef struct {
    s8 xAndTexture; /* 2 * relative x + texture variant */
    s8 z;
} TileOffset;

typedef struct {
    TileOffset offsets[640];
    s16 count[3];   /* Near, middle (visited twice), far. */
    s16 reserved;   /* Zero in all 64 records. */
} TileVisitOrder;

extern const s8 terrainYawAngles[513];
extern const TileVisitOrder terrainTileVisitOrders[64];

#endif
