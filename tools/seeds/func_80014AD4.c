/* scaleVec32To16 (32-bit -> 16-bit replace); see rounded_scale.h for shift-mask & backend notes. */
#include "rounded_scale.h"

void func_80014AD4(s16 *out, const s32 *vector, s32 scale, u32 shift) {
    s32 x = vector[0], y = vector[1], z = vector[2];

    out[0] = roundedScale(x, scale, shift);
    out[1] = roundedScale(y, scale, shift);
    out[2] = roundedScale(z, scale, shift);
}
