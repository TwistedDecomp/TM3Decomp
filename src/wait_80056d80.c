#include "pad_bios.h"

s32 _Pad1(void) {
    /* Only the first word is used. The array matches the retail stack frame. */
    volatile s32 remaining[3];

    sio[5] = 0;
    remaining[0] = 10;
    while (--remaining[0] != -1) {
    }
    return 0;
}
