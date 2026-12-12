#include "common.h"

extern u8 *D_800867C0;
extern u8 *D_800867C4;
extern u8 *D_800867C8;
extern u8 *D_800867CC;

s32 CD_vol(u8 *a0) {
    *D_800867C0 = 2;
    *D_800867C8 = a0[0];
    *D_800867CC = a0[1];
    *D_800867C0 = 3;
    *D_800867C4 = a0[2];
    *D_800867C8 = a0[3];
    *D_800867CC = 0x20;
    return 0;
}
