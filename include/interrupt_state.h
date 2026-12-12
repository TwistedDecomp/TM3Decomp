#ifndef TM3_INTERRUPT_STATE_H
#define TM3_INTERRUPT_STATE_H

#include "interrupt_callbacks.h"

typedef struct {
    void *savedStackPointer;
    u32 savedRegisters[10];
    u8 stack[0xFB0];
} InterruptStack;

typedef struct {
    u16 installed;
    u16 busy;
    InterruptHandler handlers[11];
    u16 mask, savedMask;
    u32 savedDmaControl;
    s32 savedReturnAddress;
    InterruptStack stackContext;
    u8 reserved[0x50];
} InterruptState;

extern InterruptState D_800868D8;

#endif
