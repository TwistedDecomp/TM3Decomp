#include "common.h"

extern s32 get_tw(s32 a);

void SetTexWindow(u8 *p, s32 a) {
    p[3] = 2;
    *(s32 *)(p + 4) = get_tw(a);
    *(s32 *)(p + 8) = 0;
}
