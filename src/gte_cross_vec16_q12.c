#include "gte_vector.h"
#include "gte_macros.h"

void gteCrossVec16Q12(const s16 *a, const s16 *b, s16 *out) {
    register s32 ax __asm__("$8") = a[0];
    register s32 ay __asm__("$9") = a[1];
    register s32 az __asm__("$10") = a[2];
    register s32 bx __asm__("$11") = b[0];
    register s32 by __asm__("$12") = b[1];
    register s32 bz __asm__("$13") = b[2];
    register s32 rx __asm__("$8");
    register s32 ry __asm__("$9");
    register s32 rz __asm__("$10");

    gte_ldR11R12(ax);
    gte_ldR22R23(ay);
    gte_ldR33(az);
    gte_ldir1(bx);
    gte_ldir2(by);
    gte_ldir3(bz);
    gte_op12();
    gte_stlvnl0(rx);
    gte_stlvnl1(ry);
    gte_stlvnl2(rz);
    out[0] = rx;
    out[1] = ry;
    out[2] = rz;
}
