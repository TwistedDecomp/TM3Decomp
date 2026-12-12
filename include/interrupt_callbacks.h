#ifndef TM3_INTERRUPT_CALLBACKS_H
#define TM3_INTERRUPT_CALLBACKS_H

#include "common.h"

typedef void (*InterruptHandler)(void);
typedef InterruptHandler (*CallbackSetter)(s32 index, InterruptHandler callback);

typedef struct {
    const char *name;
    CallbackSetter setDma;
    CallbackSetter setIrq;
    void *(*install)(void);
    void *(*stop)(void);
    CallbackSetter setVBlank;
    void *(*restart)(void);
    void *state;
} InterruptDriver;

extern InterruptDriver *D_80087960;
extern InterruptHandler cbIntrVSync[8];
extern InterruptHandler D_800879B4[8];
extern u32 *D_800879B0;

void dispatchDmaInterrupts(void);
CallbackSetter startIntrVSync(void);
void trapIntrVSync(void);
CallbackSetter startIntrDMA(void);
InterruptHandler setIntrVSync(s32 index, InterruptHandler callback);
InterruptHandler setDmaChannelHandler(s32 channel, InterruptHandler callback);
s32 ResetCallback(void);
s32 StopCallback(void);
s32 RestartCallback(void);
InterruptHandler InterruptCallback(s32 irq, InterruptHandler callback);
InterruptHandler DMACallback(s32 channel, InterruptHandler callback);
s32 VSyncCallback(InterruptHandler callback);
InterruptHandler VSyncCallbacks(s32 index, InterruptHandler callback);
InterruptHandler CdDataCallback(InterruptHandler callback);
InterruptHandler _SpuDataCallback(InterruptHandler callback);

#endif
