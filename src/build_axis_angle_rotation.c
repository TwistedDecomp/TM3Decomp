#include "pivot_rotation.h"

void buildAxisAngleRotation(const s16 *axis, s32 angle, Matrix *matrix) {
    Quaternion quaternion;
    quaternionFromAxisAngle(axis, angle, &quaternion);
    quaternionToMatrix(&quaternion, matrix);
}
