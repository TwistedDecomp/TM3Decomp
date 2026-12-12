#include "draw_sync.h"
#include "gpu_image.h"


void uploadMaskedVramImage(VramImageHeader *image) {
    GpuRect rect;
    u16 *cursor = (u16 *)image;
    s32 i;

    rect.x = image->x;
    rect.y = image->y;
    rect.width = image->width;
    rect.height = image->height;
    i = 0;
    if (image->width * image->height > 0) {
        do {
            cursor[sizeof(*image) / sizeof(*cursor)] |= 0x8000;
            cursor++;
            i++;
        } while (i < image->width * image->height);
    }
    LoadImage(&rect, (u32 *)(image + 1));
    DrawSync(0);
}
