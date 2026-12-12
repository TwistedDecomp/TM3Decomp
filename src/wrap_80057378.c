#include "gpu_image.h"

u16 LoadClut2(u32 *palette, s32 x, s32 y) {
    GpuRect rect;
    rect.x = x;
    rect.y = y;
    rect.width = 16;
    rect.height = 1;
    LoadImage(&rect, palette);
    return GetClut(x, y);
}
