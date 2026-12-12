#include "gpu_queue.h"

s32 syncGpuQueue(s32 mode) {
    s32 queued;

    if (mode == 0) {
        set_alarm();
        while (D_80080F78 != D_80080F7C) {
            _exeque();
            if (get_alarm())
                return -1;
        }
        while (DMA_BUSY || !GPU_READY) {
            if (get_alarm())
                return -1;
        }
        return 0;
    }

    queued = (D_80080F78 - D_80080F7C) & 0x3F;
    if (queued)
        _exeque();
    if (DMA_BUSY || !GPU_READY)
        return queued ? queued : 1;
    return queued;
}
