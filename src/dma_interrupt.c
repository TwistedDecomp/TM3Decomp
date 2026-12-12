#include "interrupt_callbacks.h"

typedef struct {
    u32 address, block, control, reserved;
} DmaChannel;

extern volatile DmaChannel *D_800879D4;
extern const char D_80089280[], D_8008929C[];
extern s32 PsyqPrintf(const char *format, ...);

static inline volatile u32 *dmaInterruptRegister(void) {
    return D_800879B0;
}

static inline u32 pendingChannels(void) {
    return (*dmaInterruptRegister() >> 24) & 0x7f;
}

void dispatchDmaInterrupts(void) {
    u32 pending;
    s32 channel;
    u32 one, controlMask;
    InterruptHandler *slot, *callbacks;
    u32 ackMask;

    pending = pendingChannels();
    if (pending) {
        one = 1;
        controlMask = 0xffffff;
        callbacks = D_800879B4;
        do {
            channel = 0;
            if (pending) {
                slot = callbacks;
                do {
                    if (channel < 7) {
                        if (pending & 1) {
                            ackMask = (one << (channel + 24)) | controlMask;
                            *dmaInterruptRegister() &= ackMask;
                            if (*slot) {
                                (*slot)();
                            }
                        }
                        slot++;
                        pending >>= 1;
                        channel++;
                    } else {
                        break;
                    }
                } while (pending);
            }
            pending = pendingChannels();
        } while (pending);
    }

    if ((*dmaInterruptRegister() & 0xff000000) == 0x80000000 || (*dmaInterruptRegister() & 0x8000)) {
        PsyqPrintf(D_80089280, *dmaInterruptRegister());
        for (channel = 0; channel < 7; channel++) {
            PsyqPrintf(D_8008929C, channel, D_800879D4[channel].address);
        }
    }
}
