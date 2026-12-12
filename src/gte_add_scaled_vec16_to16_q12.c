#include "scaled_position.h"
#include "gte_macros.h"

s16 *gteAddScaledVec16To16Q12(s16 *destination, s32 scale, const s16 *vec, const s16 *base) {
    register s16 *out __asm__("$4") = destination;
    register s32 vx __asm__("$8");
    register s32 vy __asm__("$9");
    register s32 vz __asm__("$10");
    register s32 bx __asm__("$11");
    register s32 by __asm__("$12");
    register s32 bz __asm__("$13");
    register s32 rx __asm__("$8");
    register s32 ry __asm__("$9");
    register s32 rz __asm__("$10");

    gte_lddp(scale);
    vx = vec[0];
    vy = vec[1];
    vz = vec[2];
    bx = base[0];
    by = base[1];
    bz = base[2];
    gte_ldir1(vx);
    gte_ldir2(vy);
    gte_ldir3(vz);
    gte_ldmac1(bx);
    gte_ldmac2(by);
    gte_ldmac3(bz);
    gte_gpl12();
    gte_stlvnl0(rx);
    gte_stlvnl1(ry);
    gte_stlvnl2(rz);
    out[0] = rx;
    out[1] = ry;
    out[2] = rz;
    return out;
}
