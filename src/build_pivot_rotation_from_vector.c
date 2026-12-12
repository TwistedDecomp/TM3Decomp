#include "pivot_rotation.h"
#include "rounded_multiply.h"

void buildPivotRotationFromVector(s32 *pivot, const s32 *rotation, Matrix *matrix) {
    s16 axis[4];
    s32 angle;
    getVec32DirectionAndLength(rotation, axis, &angle);
    buildPivotRotation(pivot, axis, angle, matrix);
}
