#include "rounded_vector_product.h"

void addScaledVec32To32(s32 *out, const s32 *vector, s32 scale, u32 shift) {
    s32 x;
    u32 highShift, lowShift;
    s32 y, z;
    u32 baseX, baseY, baseZ;

    x = vector[0];
    startVectorProduct(x, scale);
    highShift = 32 - shift;
    lowShift = shift - 1;
    y = vector[1];
    z = vector[2];
    baseX = out[0];
    baseY = out[1];
    baseZ = out[2];

    storeRoundedVector(out, sizeof(*out), y, z, scale, lowShift, highShift, baseX, baseY, baseZ);
}
