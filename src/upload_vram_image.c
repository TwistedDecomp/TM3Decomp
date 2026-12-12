#include "draw_sync.h"
#include "gpu_image.h"

void uploadVramImage(VramImageHeader *image) {
    GpuRect buf;
    buf.x = image->x;
    buf.y = image->y;
    buf.width = image->width;
    buf.height = image->height;
    LoadImage(&buf, (u32 *)(image + 1));
    DrawSync(0);
}
