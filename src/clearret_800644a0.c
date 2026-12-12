#include "common.h"

extern s32 D_80087C3C;

s32 _padChkVsync(void) {
    s32 old = D_80087C3C;
    D_80087C3C = 0;
    return old;
}
