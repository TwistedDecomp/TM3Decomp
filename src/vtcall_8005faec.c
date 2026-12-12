#include "interrupt_callbacks.h"

InterruptHandler DMACallback(s32 channel, InterruptHandler callback) {
    return D_80087960->setDma(channel, callback);
}
