#include "gte_vector.h"
#include "gte_macros.h"
#include "gte_dot_row.h"

s32 gteDotVec16(const s16 *left, const s16 *right) {
    register u32 xy __asm__("$8");
    register u32 zPad __asm__("$9");
    s32 dot;

    xy = ((const u32 *)right)[0];
    zPad = ((const u32 *)right)[1];
    gte_ldv0(left);
    SET_DOT_ROW(xy, zPad);
    gte_rtv0_noshift();
    gte_stmac1(dot);
    return dot;
}
