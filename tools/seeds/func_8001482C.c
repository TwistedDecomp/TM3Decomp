/* addScaledVec32To16 (32-bit -> 16-bit accumulate); see rounded_scale.h for shift-mask & backend notes. */
#include "rounded_scale.h"

void func_8001482C(s16 *out, const s32 *vector, s32 scale, u32 shift) {
    s32 x = vector[0], y = vector[1], z = vector[2];
    u32 baseX = out[0], baseY = out[1], baseZ = out[2];

    out[0] = baseX + roundedScale(x, scale, shift);
    out[1] = baseY + roundedScale(y, scale, shift);
    out[2] = baseZ + roundedScale(z, scale, shift);
}
