#include "rounded_vector_product.h"

void scaleVec16To32(s32 *out, const s16 *vector, s32 scale, u32 shift) {
    s32 x;
    u32 highShift, lowShift;
    s32 y, z;

    x = vector[0];
    startVectorProduct(x, scale);
    highShift = 32 - shift;
    lowShift = shift - 1;
    y = vector[1];
    z = vector[2];

    storeRoundedVector(out, sizeof(*out), y, z, scale, lowShift, highShift, 0, 0, 0);
}
