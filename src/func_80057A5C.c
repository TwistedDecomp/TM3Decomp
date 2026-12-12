#include "gpu_driver.h"

extern const char D_80088BBC[];

s32 ClearImage2(GpuRect *rect, u8 red, u8 green, u8 blue) {
    GraphicsDriver *driver;
    s32 color, blueBits, greenBits;

    logGpuImageRect(D_80088BBC, rect);
    blueBits = blue << 16;
    greenBits = (green << 8) | 0x80000000u;
    color = blueBits | greenBits | red;
    driver = D_80080E48;
    return driver->enqueue(driver->clear, (s32)rect, sizeof(*rect), color);
}
