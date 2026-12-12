#include "tile_map.h"

/* The map contains textured triangles and quads. Retail leaves the count
   undefined for other packet codes and writes no indices for them. */
s32 getMapPolygonVertexIndices(const MapPolygon *polygon, s32 *first, s32 *second,
                               s32 *third, s32 *fourth) {
    s32 count;
    s32 *last = fourth;

    switch (polygon->code) {
    case 0x2C:
    case 0x3C:
        *first = polygon->vertex[0];
        *second = polygon->vertex[1];
        *third = polygon->vertex[2];
        *last = polygon->vertex[3];
        count = 4;
        break;
    case 0x24:
    case 0x34:
        *first = polygon->vertex[0];
        *second = polygon->vertex[1];
        *third = polygon->vertex[2];
        count = 3;
        break;
    }
    return count;
}
