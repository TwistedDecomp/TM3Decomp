#ifndef TM3_TIM_IMAGE_H
#define TM3_TIM_IMAGE_H

#include "common.h"

enum { TIM_HAS_CLUT = 8 };

typedef struct {
    s32 size;
    s16 x, y;
    s16 width, height;
} ImageBlock;

typedef struct {
    u32 magic;
    u8 flags;
    u8 reserved[3];
    ImageBlock first;
} TimImage;

typedef struct {
    u8 u, v;
    u16 clut;
    u8 nextU, nextV;
    u16 texturePage;
} TexturePlacement;

enum {
    CARD_ICON_FIRST_PLACEMENT = 9,
    TERRAIN_PLACEMENT_COUNT = 25,
    TERRAIN_EXTENDED_PLACEMENT_COUNT = 27
};

extern TexturePlacement *terrainTexturePlacements;
extern TexturePlacement *menuTexturePlacements;
#define characterPreviewImages D_800D3BA8
extern TimImage *characterPreviewImages[];

void uploadTimImage(TimImage *image);
void positionTimImage(TimImage *image, s32 x, s32 y, s32 paletteX, s32 paletteY);

#endif
