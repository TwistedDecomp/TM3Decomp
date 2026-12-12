#include "common.h"

u8 *PsyqMemcpy(u8 *dst, u8 *src, s32 n) {
    u8 *orig;
    if (dst == 0) return 0;
    orig = dst;
    if (n > 0) {
        do {
            *dst = *src;
            src++;
            n--;
            dst++;
        } while (n > 0);
    }
    return orig;
}
