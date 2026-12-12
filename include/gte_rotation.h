#ifndef TM3_GTE_ROTATION_H
#define TM3_GTE_ROTATION_H

#include "entity_spawn.h"

typedef struct {
    s16 x, y, z, pad;
} RotationAngles;

Matrix *RotMatrix(RotationAngles *angles, Matrix *matrix);
Matrix *RotMatrixX(s32 angle, Matrix *matrix);
Matrix *RotMatrixY(s32 angle, Matrix *matrix);
Matrix *RotMatrixZ(s32 angle, Matrix *matrix);
s32 ratan2(s32 y, s32 x);

#endif
