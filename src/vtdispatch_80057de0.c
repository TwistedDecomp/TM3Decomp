#include "common.h"

extern s32 *D_80080E48;

void DrawPrim(u8 *a) {
    s32 *p;
    s32 count = a[3];
    p = D_80080E48;
    ((void(*)(s32))p[15])(0);
    p = D_80080E48;
    ((s32 (*)(s32 *, s32))p[5])((s32 *)(a + 4), count);
}
