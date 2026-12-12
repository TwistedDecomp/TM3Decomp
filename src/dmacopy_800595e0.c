#include "common.h"

extern s32 *D_80080F58;
extern s32 *D_80080F54;

s32 _cwb(s32 *src, s32 n) {
    s32 i = n - 1;
    *D_80080F58 = 0x04000000;
    if (n == 0) return 0;
    do {
        *D_80080F54 = *src;
        src++;
        i--;
    } while (i != -1);
    return 0;
}
