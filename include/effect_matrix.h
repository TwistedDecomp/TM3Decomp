#ifndef TM3_EFFECT_MATRIX_H
#define TM3_EFFECT_MATRIX_H

#include "entity_spawn.h"

typedef union {
    Matrix transform;
    struct {
        u32 pairs[4];
        s16 last;
    } rotation;
} EffectMatrix;

/* Q12 identity. Each word holds two adjacent 16-bit matrix entries. */
static inline void setIdentityRotation(EffectMatrix *matrix) {
    matrix->rotation.pairs[1] = 0;
    matrix->rotation.pairs[3] = 0;
    matrix->rotation.pairs[0] = 0x1000;
    matrix->rotation.pairs[2] = 0x1000;
    matrix->rotation.last = 0x1000;
}

/*
 * Q12 rotation-matrix helpers (retail aliases in tools/ld_placements.txt):
 *   - All five overwrite only the 3x3 rotation block m[0..8] and preserve
 *     pad (+0x12) and translation t[0..2] (+0x14..+0x1F) untouched.
 *   - setIdentityRotationMatrix (0x80014128) does not write $v0 (void).
 *   - setRotationMatrix{X,Y,Z} (0x800142E4/0x8001434C/0x800143B0) take a Q12
 *     angle (4096 = 360 deg, +1024 = +90 deg via D_80081C60) and return matrix
 *     in $v0.
 *   - setRotationMatrixXY (0x8001441C) computes Ry(yAngle) * Rx(xAngle)
 *     (applying X spin first, then Y steering) via two GTE gpf12 batches,
 *     returns matrix in $v0, and updates GTE IR0..3, MAC1..3, RGB0..2, FLAG.
 */
extern void setIdentityRotationMatrix(Matrix *matrix);
extern Matrix *setRotationMatrixX(s32 angle, Matrix *matrix);
extern Matrix *setRotationMatrixY(s32 angle, Matrix *matrix);
extern Matrix *setRotationMatrixZ(s32 angle, Matrix *matrix);
extern Matrix *setRotationMatrixXY(s32 xAngle, s32 yAngle, Matrix *matrix);
#endif
