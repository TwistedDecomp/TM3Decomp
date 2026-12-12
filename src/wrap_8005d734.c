#include "interrupt_callbacks.h"

InterruptHandler CdDataCallback(InterruptHandler callback) {
    return DMACallback(3, callback);
}
