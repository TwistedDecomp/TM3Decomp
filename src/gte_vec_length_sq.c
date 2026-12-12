#include "gte_macros.h"
#include "gte_vector.h"

s32 gteVecLengthSq(const s32 *vector) {
    u32 xSquared;
    register u32 ySquared __asm__("$8");
    register u32 zSquared __asm__("$9");

    gte_ldlvl(vector);
    gte_sqr0();
    gte_stmac1(xSquared);
    gte_stmac2(ySquared);
    gte_stmac3(zSquared);
    return (s32)(xSquared + ySquared + zSquared);
}
