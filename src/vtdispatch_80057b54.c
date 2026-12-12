#include "gpu_image.h"

extern const char D_80088BD4[];
extern s32 *D_80080E48;

typedef s32 (*QueueImage)(s32 operation, GpuRect *rect, s32 rectBytes, u32 *pixels);

s32 StoreImage(GpuRect *rect, u32 *pixels) {
    s32 *driver;

    logGpuImageRect(D_80088BD4, rect);
    driver = D_80080E48;
    return ((QueueImage)driver[2])(driver[7], rect, sizeof(*rect), pixels);
}
