#include "gpu_draw_mode.h"

extern u32 get_tw(s32 a);

void SetDrawMode(u8 *p, s32 a, s32 b, u16 c, s32 d) {
    p[3] = 2;
    *(u32*)(p + 4) = get_mode(a, b, c);
    *(u32*)(p + 8) = get_tw(d);
}
