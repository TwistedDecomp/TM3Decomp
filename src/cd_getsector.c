#include "cd_sector.h"

extern volatile u8 *D_800867C0;
extern volatile u8 *D_800867CC;
extern volatile s32 *D_800867F4;
extern volatile s32 *D_800867D0;
extern volatile s32 *D_800867F8;
extern volatile s32 *D_800867FC;
extern volatile s32 *D_80086800;
extern volatile s32 *D_80086804;

s32 CD_getsector(void *destination, s32 words) {
    *D_800867C0 = 0;
    *D_800867CC = 0x80;
    *D_800867F4 = 0x20943;
    *D_800867D0 = 0x1323;
    *D_800867F8 |= 0x8000;
    *D_800867FC = (s32)destination;
    *D_80086800 = words | 0x10000;

    while (!(*D_800867C0 & 0x40)) {
    }
    *D_80086804 = 0x11000000;
    while (*D_80086804 & 0x01000000) {
    }
    *D_800867D0 = 0x1325;
    return 0;
}
