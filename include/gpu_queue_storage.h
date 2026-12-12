#ifndef TM3_GPU_QUEUE_STORAGE_H
#define TM3_GPU_QUEUE_STORAGE_H

#include "gpu_driver.h"

typedef struct {
    GpuCommand command;
    s32 data, argument;
    u32 payload[21];
} GpuQueueEntry;

extern u8 D_800D68D0[256];
extern volatile GpuQueueEntry D_800D69D8[64];

#endif
