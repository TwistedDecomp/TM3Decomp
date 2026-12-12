#include "map_quad.h"
#include "rounded_multiply.h"


static inline void copyPoint(MapVertex *out, const s32 *position) {
    s32 x = position[0], y = position[1], z = position[2];
    out->x = x;
    out->y = y;
    out->z = z;
}

void setWheelTrailEdge(MapVertex *first, MapVertex *second, const s32 *position,
                   const s16 *axis, s32 width) {
    copyPoint(first, position);
    addScaledVec16To16(&first->x, axis, width / 2, 12);
    copyPoint(second, position);
    addScaledVec16To16(&second->x, axis, (s32)(0u - width) / 2, 12);
}
