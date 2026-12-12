#ifndef TM3_DELAYED_CALLBACK_H
#define TM3_DELAYED_CALLBACK_H

#include "common.h"

typedef void (*DelayedFunction)();

typedef struct {
    s32 ticksRemaining;
    DelayedFunction callback;
    s32 argumentCount;
    s32 arguments[8];
} DelayedCallback;

#endif
