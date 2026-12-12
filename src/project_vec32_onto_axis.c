#include "vector_projection.h"

s32 projectVec32OntoAxis(const s32 *vector, const s16 *axis, s32 *out) {
    s32 scale = dotVec32By16(vector, axis);

    scaleVec16To32(out, axis, scale, 12);
    return scale;
}
