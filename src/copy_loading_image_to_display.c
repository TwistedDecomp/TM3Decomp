#include "gpu_image.h"

void copyLoadingImageToDisplay(void) {
    GpuRect rect;
    rect.x = 0x140;
    rect.width = 0x140;
    rect.y = 0;
    rect.height = 0xF0;
    MoveImage(&rect, 0, 0);
}
