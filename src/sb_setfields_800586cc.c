#include "common.h"

void SetPriority(u8 *p, s32 a, s32 b) {
    s32 v;
    p[3] = 2;
    v = 0xE6000000;
    if (a != 0) {
        v |= 0x00000002;
    }
    *(s32 *)(p + 4) = v | (b != 0);
    *(s32 *)(p + 8) = 0;
}
