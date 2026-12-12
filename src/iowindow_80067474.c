#include "common.h"

extern u32 D_800D8CC0[];
extern u32 D_800D8CC4[];

s32 chkRC2wait(void) {
    u32 a0 = *(volatile u16 *)0x1F801120;
    if (a0 < D_800D8CC0[0]) {
        u16 t = *(volatile u16 *)0x1F801128;
        if (t != 0) {
            a0 += *(volatile u16 *)0x1F801128;
        } else {
            a0 += 0x10000;
        }
    }
    if (*(volatile u16 *)0x1F801124 & 0x200) {
        return (a0 - D_800D8CC0[0]) >= D_800D8CC4[0];
    } else {
        return ((a0 - D_800D8CC0[0]) >> 3) >= D_800D8CC4[0];
    }
}
