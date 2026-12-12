#ifndef TM3_PIVOT_ROTATION_H
#define TM3_PIVOT_ROTATION_H

#include "entity_spawn.h"

/* Signed Q12 components. One full turn is 4096 angle units. */
typedef struct {
    s32 x, y, z, w;
} Quaternion;

void quaternionFromAxisAngle(const s16 *axis, s32 angle, Quaternion *out);
void quaternionToMatrix(const Quaternion *quaternion, Matrix *matrix);
void buildAxisAngleRotation(const s16 *axis, s32 angle, Matrix *matrix);
void buildPivotRotation(s32 *pivot, const s16 *axis, s32 angle, Matrix *matrix);
void buildPivotRotationFromVector(s32 *pivot, const s32 *rotation, Matrix *matrix);
void buildPivotRotationBetweenPoints(s32 *pivot, const s32 *endpoint, s32 angle, Matrix *matrix);

#endif
