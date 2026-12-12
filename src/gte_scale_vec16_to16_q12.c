#include "scaled_position.h"
#include "gte_macros.h"

s16 *gteScaleVec16To16Q12(s16 *destination, s32 scale, const s16 *vec) {
    register s16 *out __asm__("$4") = destination;
    register s32 x __asm__("$8") = vec[0];
    register s32 y __asm__("$9") = vec[1];
    register s32 z __asm__("$10") = vec[2];
    register s32 rx __asm__("$8");
    register s32 ry __asm__("$9");
    register s32 rz __asm__("$10");

    gte_lddp(scale);
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_gpf12();
    gte_stlvnl0(rx);
    gte_stlvnl1(ry);
    gte_stlvnl2(rz);
    out[0] = rx;
    out[1] = ry;
    out[2] = rz;
    return out;
}
