#ifndef TM3_GPU_IMAGE_H
#define TM3_GPU_IMAGE_H

#include "common.h"

typedef struct {
    s16 x, y, width, height;
} GpuRect;

/* Packed disc-image header followed by width * height 16-bit VRAM words. */
typedef struct {
    u16 x, y, width, height;
} VramImageHeader;

void uploadVramImage(VramImageHeader *image);

typedef union {
    struct { u32 tag, command, source, destination, size; } fields;
    u32 words[5];
} GpuMovePacket;

extern GpuMovePacket gpuMovePacket;

s32 MoveImage(GpuRect *rect, s32 x, s32 y);
void logGpuImageRect(const char *operation, const GpuRect *rect);
s32 ClearImage(GpuRect *rect, u8 red, u8 green, u8 blue);
s32 ClearImage2(GpuRect *rect, u8 red, u8 green, u8 blue);
s32 LoadImage(GpuRect *rect, u32 *pixels);
s32 StoreImage(GpuRect *rect, u32 *pixels);
s32 LoadImage2(GpuRect *rect, u32 *pixels);
s32 StoreImage2(GpuRect *rect, u32 *pixels);
s32 MoveImage2(GpuRect *rect, s32 x, s32 y);
u16 GetTPage(s32 depth, s32 blend, s32 x, s32 y);
u16 LoadTPage(u32 *pixels, s32 depth, s32 blend, s32 x, s32 y, s32 width, s32 height);
u16 GetClut(s32 x, s32 y);

#endif
