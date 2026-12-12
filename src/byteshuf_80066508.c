#include "common.h"

void shiftPadCommandHistory(u8 *p) {
    u8 t;
    u8 *base;
    u8 *q;
    s32 i;
    u8 b0;
    u8 b1;

    t = p[0x37];
    base = *(u8 **)(p + 0xC);
    i = 0;
    p[0x37] = 0;
    q = base + 0x37;
    p[0x38] = t;
    do {
        b1 = q[1];
        b0 = q[0];
        i++;
        q[0] = 0;
        q[2] = b1;
        q[1] = b0;
        q += 0xF0;
    } while (i < 4);
}
