#include "gte_vector.h"
#include "pivot_rotation.h"

void buildPivotRotationBetweenPoints(s32 *pivot, const s32 *endpoint, s32 angle, Matrix *matrix) {
    s16 axis[4];
    s16 *direction = axis;
    u32 x = endpoint[0], y = endpoint[1], z = endpoint[2];
    u32 px = pivot[0], py = pivot[1], pz = pivot[2];

    x -= px;
    y -= py;
    z -= pz;
    axis[0] = x;
    direction[1] = y;
    direction[2] = z;

    gteNormalizeVec16To16(direction, direction);
    buildPivotRotation(pivot, direction, angle, matrix);
}
