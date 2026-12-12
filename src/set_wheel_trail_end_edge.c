#include "map_quad.h"

void setWheelTrailEndEdge(MapQuad *quad, const s32 *position, const s16 *axis, s32 width) {
    setWheelTrailEdge(&quad->corners[2], &quad->corners[3], position, axis, width);
}
