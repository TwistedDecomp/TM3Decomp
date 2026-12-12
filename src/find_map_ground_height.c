#include "map_collision.h"

s32 findMapGroundHeight(s32 x, s32 z) {
    return traceMapGroundHeight(x, -0x4000, z);
}
