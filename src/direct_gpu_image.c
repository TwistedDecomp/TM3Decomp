#include "gpu_queue.h"
#include "interrupt_callbacks.h"

extern const char D_80088CB0[], D_80088BD4[], D_80088BE0[];

static inline void startTransferTimeout(void) {
    D_80080F8C[0] = VSync(-1) + 240;
    D_80080F90[0] = 0;
}

s32 LoadImage2(GpuRect *rect, u32 *pixels) {
    logGpuImageRect(D_80088CB0, rect);
    startTransferTimeout();
    while (DMA_BUSY || !GPU_READY) {
        if (get_alarm())
            goto timeout;
    }
    DMACallback(2, GPU_dummy);
    D_80080E48->loadImage(rect, pixels);
    return 0;
timeout:
    return -1;
}

s32 StoreImage2(GpuRect *rect, u32 *pixels) {
    logGpuImageRect(D_80088BD4, rect);
    startTransferTimeout();
    while (DMA_BUSY || !GPU_READY) {
        if (get_alarm())
            goto timeout;
    }
    DMACallback(2, GPU_dummy);
    D_80080E48->storeImage(rect, pixels);
    return 0;
timeout:
    return -1;
}

typedef union {
    GpuRect rect;
    u32 words[2];
} PackedGpuRect;

s32 MoveImage2(GpuRect *rect, s32 x, s32 y) {
    logGpuImageRect(D_80088BE0, rect);
    startTransferTimeout();
    while (DMA_BUSY || !GPU_READY) {
        if (get_alarm())
            goto invalid;
    }
    DMACallback(2, GPU_dummy);
    if (rect->width == 0) {
invalid:
        return -1;
    }
    if (rect->height) {
        u32 *coordinates = &gpuMovePacket.words[2];
        u32 source = ((PackedGpuRect *)rect)->words[0];
        GraphicsDriver *driver = D_80080E48;
        u32 destination = ((u32)y << 16) | (u16)x;

        coordinates[1] = destination;
        gpuMovePacket.fields.source = source;
        coordinates[2] = ((PackedGpuRect *)rect)->words[1];
        driver->submit.list(gpuMovePacket.words);
        return 0;
    }
    return -1;
}
