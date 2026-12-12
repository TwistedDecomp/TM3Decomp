#include "gpu_image.h"

u16 LoadTPage(u32 *pixels, s32 depth, s32 blend, s32 x, s32 y, s32 width, s32 height) {
    GpuRect rect;
    rect.x = x;
    rect.height = height;
    rect.y = y;
    switch (depth) {
    case 0:
        rect.width = width / 4;
        break;
    case 1:
        rect.width = width / 2;
        break;
    case 2:
        rect.width = width;
        break;
    }
    LoadImage(&rect, pixels);
    return GetTPage(depth, blend, x, y);
}
