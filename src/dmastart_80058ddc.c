#include "common.h"

extern s32 *D_80080F74;
extern s32 *D_80080F70;
extern s32 *D_80080F68;
extern s32 *D_80080F6C;

extern s32 get_alarm(void);
extern void set_alarm(void);

s32 _otc(s32 a0, s32 a1) {
    *D_80080F74 |= 0x8000000;
    *D_80080F70 = 0;
    {
        s32 off = a1 * 4;
        off -= 4;
        *D_80080F68 = a0 + off;
    }
    *D_80080F6C = a1;
    *D_80080F70 = 0x11000002;
    set_alarm();
    if (*D_80080F70 & 0x1000000) {
        do {
            if (get_alarm())
                return -1;
        } while (*D_80080F70 & 0x1000000);
    }
    return a1;
}
