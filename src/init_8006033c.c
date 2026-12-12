#include "interrupt_callbacks.h"

extern void clearDmaHandlers(InterruptHandler *p, s32 b);

CallbackSetter startIntrDMA(void) {
    clearDmaHandlers(D_800879B4, 8);
    *D_800879B0 = 0;
    InterruptCallback(3, dispatchDmaInterrupts);
    return &setDmaChannelHandler;
}
