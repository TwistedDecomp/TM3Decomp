#include "disc_file.h"
#include "level_preview.h"
#include "tim_image.h"


s32 prepareLevelPreview(void *data, s32 fileSize) {
    const MenuPreviewOffsets *offsets = data;
    u8 *base = (u8 *)offsets;
    PreviewModel *model = (PreviewModel *)(base + offsets->modelOffset);
    PreviewLevel *levels = (PreviewLevel *)(model + 1);
    s32 levelCount = model->levelCount;
    s32 faceCount = model->faceCount;
    u32 i;

    levelPreviewModel = model;
    model->levels = levels;
    model->faces = (PreviewFace *)(levels + levelCount);
    model->vertices = (TransformAxis *)(model->faces + faceCount);

    for (i = 0; i < 16; ++i) {
        if (i != 14 && i != 15) {
            TimImage *image = (TimImage *)(base + offsets->characterImageOffsets[i]);
            TexturePlacement *placement = menuTexturePlacements;
            u32 clut, page, u, v;
            s32 x, y, paletteX, paletteY;

            characterPreviewImages[i] = image;
            clut = placement->clut;
            page = placement->texturePage;
            u = placement->u;
            v = placement->v;
            paletteY = clut >> 6;
            paletteX = (clut & 0x3F) << 4;
            x = ((page << 6) & 0x7C0) + (u >> 1);
            y = ((page << 4) & 0x100) | ((page >> 2) & 0x200) | v;
            positionTimImage(image, x, y, paletteX, paletteY);
        }
    }
    return fileSize;
}
