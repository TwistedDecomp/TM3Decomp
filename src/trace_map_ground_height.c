#include "map_collision.h"

s32 traceMapGroundHeight(s32 x, s32 y, s32 z) {
    MapVertex start;
    MapVertex end;
    MapCollisionHit hit;

    MapVertex *from = &start;
    MapVertex *to = &end;
    s32 height;

    from->x = x;
    from->y = y;
    from->z = z;
    to->x = x;
    to->z = z;
    to->y = 0x4000;
    if (traceMapSegment(from, to, 0, &hit)) {
        height = hit.position[1] >> 12;
    } else {
        height = 0x4000;
    }
    return height;
}
