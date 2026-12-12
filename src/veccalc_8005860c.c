#include "gpu_draw_area.h"

void SetDrawArea(void *a0, s16 *a1) {
    u8 *p = a0;

    p[3] = 2;
    *(s32 *)(p + 4) = get_cs(a1[0], a1[1]);
    *(s32 *)(p + 8) = get_ce(
        (s16)((u16)a1[0] + (u16)a1[2] - 1),
        (s16)((u16)a1[1] + (u16)a1[3] - 1));
}
