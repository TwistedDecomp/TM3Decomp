#include "common.h"

extern u8 *D_800867D4;
extern u8 *D_800867C0;
extern u8 *D_800867C4;
extern u8 *D_800867C8;
extern u8 *D_800867CC;

s32 CD_initvol(void) {
    u8 buf[4];

    if (*(u16 *)(D_800867D4 + 0x1B8) == 0) {
        if (*(u16 *)(D_800867D4 + 0x1BA) == 0) {
            *(u16 *)(D_800867D4 + 0x180) = 0x3FFF;
            *(u16 *)(D_800867D4 + 0x182) = 0x3FFF;
        }
    }
    *(u16 *)(D_800867D4 + 0x1B0) = 0x3FFF;
    *(u16 *)(D_800867D4 + 0x1B2) = 0x3FFF;
    *(u16 *)(D_800867D4 + 0x1AA) = 0xC001;

    buf[2] = 0x80;
    buf[0] = 0x80;
    buf[3] = 0;
    buf[1] = 0;

    *D_800867C0 = 2;
    *D_800867C8 = buf[0];
    *D_800867CC = buf[1];
    *D_800867C0 = 3;
    *D_800867C4 = buf[2];
    *D_800867C8 = buf[3];
    *D_800867CC = 0x20;
    return 0;
}
