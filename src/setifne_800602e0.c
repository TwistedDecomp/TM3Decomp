#include "interrupt_callbacks.h"

InterruptHandler setIntrVSync(s32 index, InterruptHandler callback) {
    InterruptHandler previous = cbIntrVSync[index];
    if (callback != previous) {
        cbIntrVSync[index] = callback;
    }
    return previous;
}
