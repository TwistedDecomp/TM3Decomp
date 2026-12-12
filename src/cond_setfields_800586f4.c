#include "common.h"

void SetDrawStp(u8 *p, s32 b) {
    p[3] = 2;
    *(u32 *)(p + 4) = b ? 0xE6000001 : 0xE6000000;
    *(s32 *)(p + 8) = 0;
}
