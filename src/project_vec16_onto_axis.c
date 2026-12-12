#include "vector_projection.h"

s32 projectVec16OntoAxis(const Vec3s *vector, const s16 *axis, Vec3s *out) {
    s32 components[3];
    s32 *values;
    s32 scale;
    s32 x = vector->x;
    s32 y = vector->y;
    s32 z = vector->z;

    components[0] = x;
    values = components;
    values[1] = y;
    values[2] = z;
    scale = dotVec32By16(values, axis);
    scaleVec16To16(&out->x, axis, scale, 12);
    return scale;
}
