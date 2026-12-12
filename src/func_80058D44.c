#include "common.h"

s32 get_tw(u8 *p) {
    s32 v[4];
    s32 t;
    s32 r;
    s32 g;

    if (p != 0) {
        v[0] = p[0] >> 3;
        t = -*(s16 *)(p + 4);
        v[2] = (t & 0xFF) >> 3;
        v[1] = p[2] >> 3;
        g = v[1] << 15;
        v[3] = (-*(s16 *)(p + 6) & 0xFF) >> 3;

        r = (v[0] << 10) | 0xE2000000;
        return g | r | (v[3] << 5) | v[2];
    }
    return 0;
}
