#include "interrupt_callbacks.h"

InterruptHandler setDmaChannelHandler(s32 channel, InterruptHandler callback) {
    InterruptHandler previous;
    InterruptHandler *slot = D_800879B4;

    slot += channel;
    previous = *slot;

    if (callback != previous) {
        if (callback != 0) {
            volatile u32 *dicr = D_800879B0;
            u32 status, enabled;

            *slot = callback;
            status = *dicr & 0xffffff;
            enabled = (1u << (channel + 16)) | 0x800000;
            *dicr = status | enabled;
        } else {
            volatile u32 *dicr = D_800879B0;
            *slot = 0;
            *dicr = ((*dicr & 0xffffff) | 0x800000) & ~(1u << (channel + 16));
        }
    }
    return previous;
}
