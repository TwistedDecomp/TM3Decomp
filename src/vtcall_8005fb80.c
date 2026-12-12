#include "interrupt_callbacks.h"

s32 StopCallback(void) {
    return (s32)D_80087960->stop();
}
