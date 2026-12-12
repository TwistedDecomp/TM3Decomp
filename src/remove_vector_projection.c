#include "vector_projection.h"

static inline void subtractProjection(const Vec3s *value, const Vec3s *along, Vec3s *out) {
    s32 x = value->x;
    s32 y = value->y;
    s32 z = value->z;
    s32 px = along->x;
    s32 py = along->y;
    s32 pz = along->z;

    x -= px;
    y -= py;
    z -= pz;
    out->x = x;
    out->y = y;
    out->z = z;
}

void removeVectorProjection(const Vec3s *in, const s16 *axis, Vec3s *out) {
    Vec3s projected;

    projectVec16OntoAxis(in, axis, &projected);
    subtractProjection(in, &projected, out);
}
