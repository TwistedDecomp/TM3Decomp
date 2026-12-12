#ifndef TM3_PSYQ_MATRIX_H
#define TM3_PSYQ_MATRIX_H

#include "entity_spawn.h"
#include "transform_basis.h"
#include "gte_square.h"

/* LIBGTE.H uses MATRIX for the same nine halfwords and three translations. */
Matrix *MulMatrix(Matrix *left, Matrix *right);
/* MulMatrix0 writes the rotation. CompMatrix also composes the translation. */
Matrix *MulMatrix0(Matrix *left, Matrix *right, Matrix *result);
Matrix *CompMatrix(Matrix *left, Matrix *right, Matrix *result);
void PushMatrix(void);
void PopMatrix(void);
void SetRotMatrix(Matrix *matrix);
void SetTransMatrix(Matrix *matrix);

/* TransformAxis and GteVector have the SDK SVECTOR and VECTOR layouts. */
GteVector *ApplyMatrix(const Matrix *matrix, const TransformAxis *input, GteVector *output);
TransformAxis *ApplyMatrixSV(const Matrix *matrix, const TransformAxis *input, TransformAxis *output);
Matrix *TransposeMatrix(const Matrix *input, Matrix *output);
void RotTrans(const TransformAxis *input, GteVector *output, s32 *flags);
void OuterProduct0(const GteVector *left, const GteVector *right, GteVector *output);
s32 RotTransPers3(const TransformAxis *v0, const TransformAxis *v1, const TransformAxis *v2,
                  s32 *xy0, s32 *xy1, s32 *xy2, s32 *interpolation, s32 *flags);
s32 RotTransPers4(const TransformAxis *v0, const TransformAxis *v1, const TransformAxis *v2,
                  const TransformAxis *v3, s32 *xy0, s32 *xy1, s32 *xy2, s32 *xy3,
                  s32 *interpolation, s32 *flags);

#endif
