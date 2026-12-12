#include "tile_map.h"

void getMapPolygonCentroid(const MapPolygon *polygon, const MapVertex *vertices,
                           TransformVector *center) {
    s32 indices[4];
    s32 i, count;

    count = getMapPolygonVertexIndices(polygon, indices, indices + 1, indices + 2, indices + 3);
    i = 0;
    center->x = 0;
    center->y = 0;
    center->z = 0;

    for (; i < count; i++) {
        const MapVertex *vertex = &vertices[indices[i]];
        s32 x = center->x, y = center->y, z = center->z;
        x += vertex->x;
        y += vertex->y;
        z += vertex->z;
        center->x = x;
        center->y = y;
        center->z = z;
    }
    center->x /= count;
    center->y /= count;
    center->z /= count;
}
