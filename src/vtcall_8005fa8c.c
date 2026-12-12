#include "interrupt_callbacks.h"

s32 ResetCallback(void) {
    return (s32)D_80087960->install();
}
