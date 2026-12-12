#include "interrupt_callbacks.h"

void clearVBlankHandlers(InterruptHandler *p, s32 n) {
    s32 i;

    i = n - 1;
    if (n == 0) {
        return;
    }
    do {
        *p++ = 0;
    } while (--i != -1);
}
