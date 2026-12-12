#include "interrupt_callbacks.h"

InterruptHandler VSyncCallbacks(s32 index, InterruptHandler callback) {
    return D_80087960->setVBlank(index, callback);
}
