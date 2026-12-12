#include "vector_projection.h"

void removeVectorProjection32(const s32 *vector, const s16 *axis, s32 *out) {
    s32 projected[3];
    const s32 *along;
    s32 x, y, z, px, py, pz;

    projectVec32OntoAxis(vector, axis, projected);
    x = vector[0];
    y = vector[1];
    px = projected[0];
    z = vector[2];
    x = (u32)x - px;
    along = projected;
    py = along[1];
    pz = along[2];
    out[0] = x;
    y = (u32)y - py;
    z = (u32)z - pz;
    out[1] = y;
    out[2] = z;
}
