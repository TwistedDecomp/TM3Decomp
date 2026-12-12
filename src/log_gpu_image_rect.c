#include "gpu_environment.h"
#include "gpu_driver.h"

extern const char D_80088B8C[], D_80088B98[], D_80088BAC[];
extern GraphicsDisplayState D_80080E52;

void logGpuImageRect(const char *operation, const GpuRect *rect) {
    GraphicsDisplayState *display = &D_80080E52;

    switch (display->debugLevel) {
    case 1:
        if (rect->width > display->vramWidth || rect->width + rect->x > display->vramWidth ||
            rect->y > display->vramHeight || rect->y + rect->height > display->vramHeight ||
            rect->width <= 0 || rect->x < 0 || rect->y < 0 || rect->height <= 0) {
            D_80080E4C(D_80088B8C, operation);
            D_80080E4C(D_80088B98, rect->x, rect->y, rect->width, rect->height);
        }
        break;
    case 2:
        D_80080E4C(D_80088BAC, operation);
        D_80080E4C(D_80088B98, rect->x, rect->y, rect->width, rect->height);
        break;
    }
}
