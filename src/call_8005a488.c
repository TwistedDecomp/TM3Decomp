#include "interrupt_callbacks.h"
#include "gpu_queue.h"

void GPU_dummy(void) {
    DMACallback(2, (InterruptHandler)_exeque);
}
