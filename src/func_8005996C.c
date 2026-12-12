#include "gpu_queue.h"
#include "gpu_environment.h"
#include "interrupt_callbacks.h"

extern s32 D_80080F84;

s32 _exeque(void) {
    if (DMA_BUSY) {
        return 1;
    }

    D_80080F84 = SetIntrMask(0);
    while (D_80080F78 != D_80080F7C && !DMA_BUSY) {
        if (((D_80080F7C + 1) & 63) == D_80080F78 &&
            !D_80080E50.drawSyncCallback) {
            DMACallback(2, 0);
        }

        while (!GPU_READY) {
        }
        D_800D69D8[D_80080F7C].command(D_800D69D8[D_80080F7C].data,
                                       D_800D69D8[D_80080F7C].argument);
        D_80080F7C = (D_80080F7C + 1) & 63;
    }
    SetIntrMask(D_80080F84);

    if (D_80080F78 == D_80080F7C && !DMA_BUSY &&
        D_80080E50.callbackPending && D_80080E50.drawSyncCallback) {
        D_80080E50.callbackPending = 0;
        D_80080E50.drawSyncCallback();
    }
    return (D_80080F78 - D_80080F7C) & 63;
}
