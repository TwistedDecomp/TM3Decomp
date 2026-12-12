#include "vblank.h"
#include "interrupt_callbacks.h"

extern s32 *D_800879A4;
extern void clearVBlankHandlers(InterruptHandler *p, s32 b);

CallbackSetter startIntrVSync(void) {
    *D_800879A4 = 0x107;
    Vcount = 0;
    clearVBlankHandlers(cbIntrVSync, 8);
    InterruptCallback(0, &trapIntrVSync);
    return &setIntrVSync;
}
