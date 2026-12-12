#include "octagonal_distance.h"

s32 approximateDistance2D(s32 dx, s32 dy) {
    s32 horizontal = axisMagnitude(dx);
    s32 vertical = axisMagnitude(dy);
    return octagonalDistance(horizontal, vertical);
}
