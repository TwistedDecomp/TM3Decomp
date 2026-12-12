#include "gte_vector.h"
#include "gte_macros.h"

s32 *gteRotateVec16To32(const s16 *input, s32 *destination) {
    register s32 *output __asm__("$5") = destination;
    gte_ldv0(input);
    gte_rtv0();
    gte_stlvnl(output);
    return output;
}
