#include "interrupt_callbacks.h"

s32 RestartCallback(void) {
    return (s32)D_80087960->restart();
}
