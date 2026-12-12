#include "interrupt_callbacks.h"

InterruptHandler _SpuDataCallback(InterruptHandler callback) {
    return DMACallback(4, callback);
}
