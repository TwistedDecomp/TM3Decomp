#ifndef TM3_CARD_TITLE_H
#define TM3_CARD_TITLE_H

#include "common.h"

enum { CARD_TITLE_BYTES = 64, CARD_TITLE_GLYPHS = CARD_TITLE_BYTES / 2 };

typedef struct {
    s8 high, low;
} CardTitleCode;

typedef struct {
    u16 wideBase;
    u16 asciiBase;
} CardTitleCharacterRange;

extern const CardTitleCharacterRange cardTitleCharacterRanges[3];
extern const u16 cardTitlePunctuation[33];
extern u8 cardGlyphUploadBuffer[1024];
extern s8 cachedWideCardTitle[CARD_TITLE_BYTES + 1];

s32 getCardTitleGlyphBitmap(u8 *character);
s32 uploadCardTitleGlyphs(u8 *text, s16 x, s16 y);
s32 encodeCardTitleCharacter(u8 character);
u8 decodeCardTitleCharacter(s32 code);
s32 looksLikeNarrowCardTitle(s8 *text);
void decodeCardTitleString(u8 *src, u8 *dst);
void encodeCardTitleString(const u8 *src, u8 *dst);

#endif
