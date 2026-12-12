#ifndef TM3_CARD_ICON_H
#define TM3_CARD_ICON_H

#include "menu_primitives.h"
#include "card_transfer.h"
#include "tim_image.h"

typedef struct CardFileHeader {
    u16 magic;
    u8 iconType, blocks;
    u8 title[64], reserved44[28];
    u32 palette[8];
    u32 icons[3][32];
} CardFileHeader;

typedef struct {
    s16 x, y;
    u8 u, v;
    u16 page;
} CardIconVertex;

typedef struct {
    GpuTag tag;
    u8 red, green, blue, code;
    CardIconVertex vertex[4];
} CardIconQuad;

typedef struct {
    GpuTag tag;
    u8 red, green, blue, code;
    s16 x, y, width, height;
} CardIconTile;

extern const u16 saveCardPalette[16];
extern const u8 saveCardFrames[3][16][8];

extern u32 cardFileHeaderReadMask;
extern u8 cardIconAnimationTicks[];
#define cardFileHeaders D_800D4A38
extern CardFileHeader cardFileHeaders[CARD_SLOT_COUNT];

void drawCardSlotIcon(s32 x, s32 y, s32 slot, s32 width, s32 height,
                   TexturePlacement *placements, s32 buffer, GpuTag *head);
void drawCardSlotGrid(s32 left, s32 top, s32 columns, s32 gapX, s32 gapY,
                   s32 selected, TexturePlacement *placements, s32 buffer, GpuTag *head);

static inline void advanceCardIcon(s32 slot) {
    ++cardIconAnimationTicks[slot];
    if (cardIconAnimationTicks[slot] >= (cardFileHeaders[slot].iconType - 0x10) * 8) {
        cardIconAnimationTicks[slot] = 0;
    }
}

static inline void setCardIconTile(CardIconTile *tile, s32 x, s32 y, s32 width, s32 height, u8 red) {
    tile->tag.length = 3;
    tile->code = 0x60;
    tile->red = red;
    tile->green = 0;
    tile->blue = 0;
    tile->x = x;
    tile->y = y;
    tile->width = width;
    tile->height = height;
}

static inline void setCardSlotQuad(FlatQuad *quad, s32 x, s32 y, s32 width, s32 height,
                                   u8 redGreen, u8 blue) {
    quad->tag.length = 5;
    quad->code = 0x28;
    quad->red = quad->green = redGreen;
    quad->blue = blue;
    quad->xy[0] = quad->xy[4] = x;
    quad->xy[2] = quad->xy[6] = (u32)x + width;
    quad->xy[1] = quad->xy[3] = y;
    quad->xy[5] = quad->xy[7] = (u32)y + height;
}

#endif
