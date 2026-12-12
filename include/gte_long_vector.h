#ifndef TM3_GTE_LONG_VECTOR_H
#define TM3_GTE_LONG_VECTOR_H

#include "entity_spawn.h"
#include "transform_basis.h"

TransformVector *ApplyMatrixLV(Matrix *matrix, TransformVector *input, TransformVector *output);

Matrix *ScaleMatrix(Matrix *matrix, TransformVector *scale);

#endif
