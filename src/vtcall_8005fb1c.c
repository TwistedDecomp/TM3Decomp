#include "interrupt_callbacks.h"

s32 VSyncCallback(InterruptHandler callback) {
    return (s32)D_80087960->setVBlank(4, callback);
}
