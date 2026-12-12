#include "common.h"

s32 PsyqStrlen(const s8 *s) {
    s32 n = 0;
    s32 ret = 0;

    if (s != 0) {
        while (*s++) {
            n++;
        }
        ret = n;
    }
    return ret;
}
