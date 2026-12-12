#include "tim_image.h"
#include "draw_sync.h"
#include "gpu_image.h"

s32 uploadAndCopyMenuTim(TimImage *image) {
    GpuRect rect;

    uploadTimImage(image);
    rect.x = 0x140;
    rect.width = 0x140;
    rect.y = 0;
    rect.height = 0xF0;
    MoveImage(&rect, 0, 0xF0);
    DrawSync(0);
    return 0;
}
