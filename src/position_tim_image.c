#include "tim_image.h"

static inline ImageBlock *placePalette(TimImage *image, s32 x, s32 y) {
    ImageBlock *block = &image->first;

    block->x = x;
    block->y = y;
    return (ImageBlock *)((u8 *)block + image->first.size);
}

void positionTimImage(TimImage *image, s32 x, s32 y, s32 paletteX, s32 paletteY) {
    ImageBlock *block;

    if (image->flags & TIM_HAS_CLUT) {
        block = placePalette(image, paletteX, paletteY);
    } else {
        block = &image->first;
    }
    block->x = x;
    block->y = y;
}
