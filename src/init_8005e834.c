#include "common.h"

extern u8 *D_800867C0;
extern u8 *D_800867CC;
extern u8 *D_800867C8;
extern u8 D_800867D8[];
extern u8 *D_800867D0;

s32 CD_flush(void) {
    *D_800867C0 = 1;
    if (*D_800867CC & 7) {
        do {
            *D_800867C0 = 1;
            *D_800867CC = 7;
            *D_800867C8 = 7;
        } while (*D_800867CC & 7);
    }
    {
        volatile u8 *d = D_800867D8;
        d[2] = 0;
        d[1] = d[2];
        d[0] = 2;
    }
    *D_800867C0 = 0;
    *D_800867CC = 0;
    return *(s32 *)D_800867D0 = 0x1325;
}
