#include "common.h"

extern u32 *D_80087A84[];

void selectSpuDmaReadTiming(void) {
    u32 *p = D_80087A84[0];
    *p = (*p & 0xF0FFFFFF) | 0x22000000;
}
