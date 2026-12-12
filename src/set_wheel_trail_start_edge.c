#include "map_quad.h"

void setWheelTrailStartEdge(MapQuad *quad, const s32 *position, const s16 *axis, s32 width) {
    setWheelTrailEdge(&quad->corners[0], &quad->corners[1], position, axis, width);
}
