#include "pivot_rotation.h"

static inline s32 roundedProduct(s32 a, s32 twiceB) {
    return (a * twiceB + 0x800) >> 12;
}

void quaternionToMatrix(const Quaternion *q, Matrix *matrix) {
    s32 x = q->x, y = q->y, z = q->z, w = q->w;
    s32 x2 = 2 * x, y2 = 2 * y, z2 = 2 * z;
    s32 wx = roundedProduct(w, x2);
    s32 wy = roundedProduct(w, y2);
    s32 wz = roundedProduct(w, z2);
    s32 xy = roundedProduct(x, y2);
    s32 yy = roundedProduct(y, y2);
    s32 zz = roundedProduct(z, z2);
    s32 xz = roundedProduct(x, z2);
    s32 xx = roundedProduct(x, x2);
    s32 yz = roundedProduct(y, z2);

    matrix->t[0] = matrix->t[1] = matrix->t[2] = 0;
    matrix->m[0] = 0x1000 - (yy + zz);
    matrix->m[1] = xy - wz;
    matrix->m[2] = xz + wy;
    matrix->m[3] = xy + wz;
    matrix->m[4] = 0x1000 - (xx + zz);
    matrix->m[5] = yz - wx;
    matrix->m[6] = xz - wy;
    matrix->m[7] = yz + wx;
    matrix->m[8] = 0x1000 - (xx + yy);
}
