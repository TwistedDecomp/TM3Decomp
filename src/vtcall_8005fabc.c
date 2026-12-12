#include "interrupt_callbacks.h"

InterruptHandler InterruptCallback(s32 index, InterruptHandler callback) {
    return D_80087960->setIrq(index, callback);
}
