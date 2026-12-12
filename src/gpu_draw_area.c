#include "gpu_draw_area.h"

extern s16 D_80080E54;
extern s16 D_80080E56;

u32 get_cs(s16 x, s16 y) {
    x = x < 0 ? 0 : x > D_80080E54 - 1 ? D_80080E54 - 1 : x;
    y = y < 0 ? 0 : y > D_80080E56 - 1 ? D_80080E56 - 1 : y;
    return (((y & 0x3ff) << 10) | 0xe3000000u) | (x & 0x3ff);
}

u32 get_ce(s16 x, s16 y) {
    x = x < 0 ? 0 : x > D_80080E54 - 1 ? D_80080E54 - 1 : x;
    y = y < 0 ? 0 : y > D_80080E56 - 1 ? D_80080E56 - 1 : y;
    return (((y & 0x3ff) << 10) | 0xe4000000u) | (x & 0x3ff);
}
