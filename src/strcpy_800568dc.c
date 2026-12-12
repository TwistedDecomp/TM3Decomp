#include "common.h"

s8 *PsyqStrcpy(s8 *dst, s8 *src) {
    s8 *orig;
    if (dst == 0) return 0;
    if (src == 0) return 0;
    orig = dst;
    while ((*dst++ = *src++) != 0);
    return orig;
}
