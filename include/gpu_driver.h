#ifndef TM3_GPU_DRIVER_H
#define TM3_GPU_DRIVER_H

#include "gpu_image.h"

typedef void (*GpuCommand)(s32, s32);

typedef struct {
    const char *name;
    u32 field04;
    s32 (*enqueue)(GpuCommand command, s32 data, s32 size, s32 arg);
    GpuCommand clear;
    s32 (*writeControl)(u32 command);
    u32 field14;
    union {
        GpuCommand command;
        void (*list)(u32 *packet);
    } submit;
    s32 (*storeImage)(GpuRect *rect, u32 *pixels);
    s32 (*loadImage)(GpuRect *rect, u32 *pixels);
    u32 field24;
    s32 (*readControlCache)(s32 opcode);
    s32 (*clearReverse)(s32 address, s32 count);
    u32 field30;
    s32 (*reset)(s32 mode);
    u32 field38;
    s32 (*sync)(s32 mode);
} GraphicsDriver;

extern GraphicsDriver *D_80080E48;
extern s32 (*D_80080E4C)(const char *, ...);

#endif
