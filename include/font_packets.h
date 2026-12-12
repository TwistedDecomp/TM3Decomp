#ifndef TM3_FONT_PACKETS_H
#define TM3_FONT_PACKETS_H

#include "gpu_tag.h"
#include "gpu_draw_mode.h"

typedef struct {
    u8 left, top, right, bottom;
} GlyphBounds;

/* Glyph bounds start at byte 21 in proportional fonts. */
#define GAME_FONT_FIELDS \
    u8 u, v; \
    u16 page, clut, field06; \
    s32 proportional; \
    u8 height, width, cellWidth, cellHeight; \
    u8 columns, firstCharacter, spaceWidth, spacing, lineHeight;

typedef struct {
    GAME_FONT_FIELDS
    GlyphBounds glyphs[0];
} GameFont;

typedef union {
    struct {
        GAME_FONT_FIELDS
        GlyphBounds glyphs[64];
    } atlas;
    GameFont font;
} ProportionalFont;

#undef GAME_FONT_FIELDS

typedef struct {
    GpuTag tag;
    u8 red, green, blue, code;
    s16 x, y;
    u8 u, v;
    u16 clut;
    s16 width, height;
} HudSprite;

typedef struct {
    HudSprite sprites[512];
    HudSprite *spriteCursor;
    DrawModePacket modes[96];
    DrawModePacket *modeCursor;
} TextPacketBuffer;

s32 setProportionalGlyphSprite(HudSprite *sprite, const GameFont *font, s32 character);
s32 setFixedGlyphSprite(HudSprite *sprite, const GameFont *font, s32 character);
s32 measureGameText(const GameFont *font, const char *text);
s32 centerGameText(s32 *offset, const GameFont *font, const char *text, s32 width);
s32 rightAlignGameText(s32 *offset, const GameFont *font, const char *text, s32 width);

#endif
