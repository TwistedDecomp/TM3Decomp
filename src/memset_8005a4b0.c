#include "common.h"

void gpuMemset(u8 *p, s32 v, s32 n) {
    s32 i;

    i = n - 1;
    if (n == 0) {
        return;
    }
    do {
        *p++ = (u8)v;
    } while (--i != -1);
}
