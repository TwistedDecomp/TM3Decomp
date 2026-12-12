#include "draw_sync.h"
#include "gpu_image.h"
#include "tim_image.h"

void uploadTimImage(TimImage *image) {
    GpuRect rect;
    ImageBlock *pixels;
    TimImage *direct = image;

    if (image->flags & TIM_HAS_CLUT) {
        ImageBlock *palette = &image->first;

        rect.x = palette->x;
        rect.y = palette->y;
        rect.width = palette->width;
        rect.height = palette->height;
        LoadImage(&rect, (u32 *)(palette + 1));
        DrawSync(0);
        pixels = (ImageBlock *)((u8 *)palette + image->first.size);
    } else {
        pixels = &direct->first;
    }

    rect.x = pixels->x;
    rect.y = pixels->y;
    rect.width = pixels->width;
    rect.height = pixels->height;
    LoadImage(&rect, (u32 *)(pixels + 1));
    DrawSync(0);
}
