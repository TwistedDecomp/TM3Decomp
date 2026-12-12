#include "vblank.h"
#include "interrupt_callbacks.h"

void trapIntrVSync(void) {
    s32 i;
    Vcount = (u32)Vcount + 1;
    for (i = 0; i < 8; i++) {
        if (cbIntrVSync[i] != 0) {
            cbIntrVSync[i]();
        }
    }
}
