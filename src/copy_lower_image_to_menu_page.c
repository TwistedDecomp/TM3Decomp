#include "gpu_image.h"

void copyLowerImageToMenuPage(void) {
    GpuRect rect;
    rect.x = 0;
    rect.y = 0xF0;
    rect.width = 0x140;
    rect.height = 0xF0;
    MoveImage(&rect, 0x140, 0);
}
