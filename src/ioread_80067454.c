#include "common.h"

extern s32 D_800D8CC0[];
extern s32 D_800D8CC4[];

void setRC2wait(s32 a) {
    u16 v = *(volatile u16 *)0x1F801120;
    D_800D8CC4[0] = a;
    D_800D8CC0[0] = v;
}
