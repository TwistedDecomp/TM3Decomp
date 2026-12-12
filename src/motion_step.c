#include "contact_points.h"
#include "rounded_multiply.h"


static inline void setModelVertex(ModelVertex *out, s32 x, s32 y, s32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void copyPosition(ModelVertex *out, const ModelVertex *in) {
    setModelVertex(out, in->x, in->y, in->z);
}

static inline void clearVector(s32 *vector) {
    vector[0] = 0;
    vector[1] = 0;
    vector[2] = 0;
}

void advanceContactPoint(ContactPoint *point) {
    addScaledVec32To32(point->velocity, point->acceleration, point->accelerationScale, 18);
    copyPosition(&point->previousPosition, &point->transformed);
    addScaledVec32To32(point->fixed, point->velocity, 0x2222, 18);
    setModelVertex(&point->transformed, (s32)(point->fixed[0] + 0x800u) >> 12,
                      (s32)(point->fixed[1] + 0x800u) >> 12,
                      (s32)(point->fixed[2] + 0x800u) >> 12);
    clearVector(point->acceleration);
    clearVector(point->impulse);
    clearVector(point->springForce);
}
