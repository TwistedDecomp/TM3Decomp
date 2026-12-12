#include "font_packets.h"

s32 setFixedGlyphSprite(HudSprite *sprite, const GameFont *font, s32 character) {
    s32 index;
    s32 columns;

    sprite->width = font->width;
    sprite->height = font->height;
    index = character - font->firstCharacter;
    columns = font->columns;
    sprite->u = font->u + font->cellWidth * (index % columns);
    sprite->v = font->v + font->cellHeight * (index / columns);
    return font->width;
}
