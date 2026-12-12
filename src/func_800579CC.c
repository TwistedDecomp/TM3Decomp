#include "gpu_driver.h"

extern const char D_80088BB0[];

s32 ClearImage(GpuRect *rect, u8 red, u8 green, u8 blue) {
    GraphicsDriver *driver;
    u32 color;

    logGpuImageRect(D_80088BB0, rect);
    color = ((u32)blue << 16) | ((u32)green << 8) | red;
    driver = D_80080E48;
    return driver->enqueue(driver->clear, (s32)rect, sizeof(*rect), color);
}
