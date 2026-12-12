/* scaleVec16To32 (16-bit -> 32-bit replace); see rounded_scale.h for shift-mask & backend notes. */
#include "rounded_scale.h"

void func_80014B6C(s32 *out, const s16 *vector, s32 scale, u32 shift) {
    s32 x = vector[0], y = vector[1], z = vector[2];

    out[0] = roundedScale(x, scale, shift);
    out[1] = roundedScale(y, scale, shift);
    out[2] = roundedScale(z, scale, shift);
}
