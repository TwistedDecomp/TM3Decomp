#include "gpu_image.h"
#include "tile_map.h"

typedef struct {
    char filename[24];
    GpuRect destination;
    u32 reserved20;
    s32 frameCount;
    u32 pixelOffsets[0];
} TextureAnimation;

typedef struct {
    u8 index;
    u8 padding[3];
} TextureAnimationCursor;

extern u8 textureAnimationFrames[8];
TextureAnimationCursor textureAnimationCursor = {0};
u32 *textureAnimationOffsets;
u32 texturePixelBaseAddress;

void uploadNextTextureFrame(void) {
    u16 count = activeTileMap->textureAnimationCount;
    u8 *frame;
    u32 *offsets;
    TextureAnimation *animation;
    u8 *payload;
    u32 pixelOffset;

    if (count == 0)
        return;
    if (textureAnimationCursor.index >= (u32)count)
        textureAnimationCursor.index = 0;

    offsets = textureAnimationOffsets;
    payload = (u8 *)offsets + offsets[textureAnimationCursor.index];
    /* Each table offset points one word past the start of its record. */
    animation = (TextureAnimation *)(payload - sizeof(u32));
    frame = &textureAnimationFrames[textureAnimationCursor.index];
    if (*frame >= animation->frameCount)
        *frame = 0;

    pixelOffset = animation->pixelOffsets[textureAnimationFrames[textureAnimationCursor.index]] & 0xFFFFFF;
    LoadImage(&animation->destination, (u32 *)(pixelOffset + texturePixelBaseAddress));
    textureAnimationFrames[textureAnimationCursor.index]++;
    textureAnimationCursor.index++;
}
