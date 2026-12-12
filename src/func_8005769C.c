#include "gpu_driver.h"
#include "gpu_environment.h"
#include "interrupt_callbacks.h"

extern const char D_80088B34[];

s32 SetGraphQueue(s32 mode) {
    const u32 requestedMode = mode;
    u8 *queueMode = &D_80080E50.queueMode;
    s32 previousMode = *queueMode;

    if (D_80080E50.debugLevel >= 2) {
        D_80080E4C(D_80088B34, mode);
    }
    if (requestedMode != *queueMode) {
        D_80080E48->reset(1);
        *queueMode = requestedMode;
        DMACallback(2, 0);
    }
    return previousMode;
}
