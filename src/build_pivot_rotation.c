#include "pivot_rotation.h"

void buildPivotRotation(s32 *pivot, const s16 *axis, s32 angle, Matrix *matrix) {
    buildAxisAngleRotation(axis, angle, matrix);

    /* Translation is pivot - R * pivot, so the pivot stays fixed. */
    matrix->t[0] =
        pivot[0] - ((matrix->m[0] * pivot[0] + matrix->m[1] * pivot[1] + matrix->m[2] * pivot[2] + 0x800) >> 12);

    matrix->t[1] =
        pivot[1] - ((matrix->m[3] * pivot[0] + matrix->m[4] * pivot[1] + matrix->m[5] * pivot[2] + 0x800) >> 12);

    matrix->t[2] =
        pivot[2] - ((matrix->m[6] * pivot[0] + matrix->m[7] * pivot[1] + matrix->m[8] * pivot[2] + 0x800) >> 12);
}
