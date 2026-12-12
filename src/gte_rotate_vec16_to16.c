#include "gte_vector.h"
#include "gte_macros.h"

s16 *gteRotateVec16To16(const s16 *input, s16 *destination) {
    register s16 *output __asm__("$5") = destination;
    register s32 x __asm__("$8");
    register s32 y __asm__("$9");
    register s32 z __asm__("$10");

    gte_ldv0(input);
    gte_rtv0();
    gte_stlvnl0(x);
    gte_stlvnl1(y);
    gte_stlvnl2(z);
    output[0] = x;
    output[1] = y;
    output[2] = z;
    return output;
}
