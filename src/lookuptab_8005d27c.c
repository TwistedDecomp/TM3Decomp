#include "common.h"

extern void *D_800865A0[];
extern u8 D_80088F40[];

void *CdIntstr(u32 a) {
    a &= 0xFF;
    if (a >= 7) {
        return D_80088F40;
    }
    return D_800865A0[a];
}
