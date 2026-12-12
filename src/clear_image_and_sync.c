#include "gpu_image.h"
#include "draw_sync.h"

void clearImageAndSync(s16 x, s16 y, s16 width, s16 height, s32 red, s32 green, s32 blue) {
    GpuRect rect;

    rect.x = x;
    rect.y = y;
    rect.width = width;
    rect.height = height;
    ClearImage(&rect, (u8)red, (u8)green, (u8)blue);
    DrawSync(0);
}
