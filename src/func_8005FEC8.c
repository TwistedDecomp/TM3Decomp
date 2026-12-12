#include "interrupt_state.h"

extern volatile u16 *D_80087968;
extern void ChangeClearPAD(s32 clear);
extern void ChangeClearRCnt(s32 channel, s32 clear);

enum { FIRST_COUNTER_IRQ = 4, ROOT_COUNTERS = 3 };

InterruptHandler setIntr(s32 channel, InterruptHandler handler) {
    InterruptHandler *handlers = D_800868D8.handlers;
    InterruptHandler old = handlers[channel];
    u32 mask;
    s32 timer;

    if (handler == old) {
        return old;
    }

    if (D_800868D8.installed) {
        mask = *D_80087968;
        *D_80087968 = 0;
        if (handler) {
            handlers[channel] = handler;
            mask |= 1 << channel;
            D_800868D8.mask |= 1 << channel;
        } else {
            handlers[channel] = 0;
            mask &= ~(1 << channel);
            D_800868D8.mask &= ~(1 << channel);
        }
        if (channel == 0) {
            s32 clear = !handler;
            ChangeClearPAD(clear);
            ChangeClearRCnt(3, clear);
        }
        for (timer = 0; timer < ROOT_COUNTERS; timer++) {
            if (channel == FIRST_COUNTER_IRQ + timer) {
                ChangeClearRCnt(timer, !handler);
            }
        }
        *D_80087968 = mask;
    }
    return old;
}
