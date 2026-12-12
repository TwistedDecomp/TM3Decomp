#ifndef TM3_VECTOR_PROJECTION_H
#define TM3_VECTOR_PROJECTION_H

#include "common.h"
#include "rounded_multiply.h"

typedef struct {
    s16 x, y, z;
} Vec3s;

/* Scale the Q12 axis by the rounded dot product and return that dot product.
 * With a unit axis the result is the component of vector along the axis. */
s32 projectVec32OntoAxis(const s32 *vector, const s16 *axis, s32 *out);
s32 projectVec16OntoAxis(const Vec3s *vector, const s16 *axis, Vec3s *out);

/* Subtract the projected component. Both forms accept out == vector. */
void removeVectorProjection32(const s32 *vector, const s16 *axis, s32 *out);
void removeVectorProjection(const Vec3s *vector, const s16 *axis, Vec3s *out);

#endif
