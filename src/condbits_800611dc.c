#include "common.h"

extern s32 *D_80087A80;

void _spu_FsetPCR(s32 a) {
    *D_80087A80 = *D_80087A80 & 0xFFF8FFFF;
    if (a != 0) {
        *D_80087A80 = *D_80087A80 | 0x30000;
    } else {
        *D_80087A80 = *D_80087A80 | 0x50000;
    }
}
