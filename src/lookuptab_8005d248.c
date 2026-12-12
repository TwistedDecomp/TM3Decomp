#include "common.h"

extern void *D_80086520[];
extern u8 D_80088F40[];

void *CdComstr(u32 a) {
    a &= 0xFF;
    if (a >= 0x1C) {
        return D_80088F40;
    }
    return D_80086520[a];
}
