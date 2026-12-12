#include "scaled_position.h"
#include "gte_macros.h"

s32 *gteAddScaledVec16To32Q12(s32 *destination, s32 scale, const s16 *vec, const s32 *base) {
    register s32 *out __asm__("$4") = destination;
    register s32 x __asm__("$8");
    register s32 y __asm__("$9");
    register s32 z __asm__("$10");

    gte_lddp(scale);
    x = vec[0];
    y = vec[1];
    z = vec[2];
    gte_ldlvnl(base);
    gte_ldir1(x);
    gte_ldir2(y);
    gte_ldir3(z);
    gte_gpl12();
    gte_stlvnl(out);
    return out;
}
