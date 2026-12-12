#include "common.h"

extern s32 sin_1(s32 a);

s32 rsin(s32 a) {
    if (a < 0) {
        return -sin_1((-a) & 0xFFF);
    }
    return sin_1(a & 0xFFF);
}
