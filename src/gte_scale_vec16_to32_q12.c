#include "scaled_position.h"
#include "gte_macros.h"

s32 *gteScaleVec16To32Q12(s32 *destination, s32 scale, const s16 *vec) {
    register s32 *out __asm__("$4") = destination;
    register s32 x __asm__("$8") = vec[0];
    register s32 y __asm__("$9") = vec[1];
    register s32 z __asm__("$10") = vec[2];

    gte_lddp(scale);
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_gpf12();
    gte_stlvnl(out);
    return out;
}
