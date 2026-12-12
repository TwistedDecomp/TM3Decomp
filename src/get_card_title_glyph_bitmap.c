#include "card_title.h"

extern s32 Krom2RawAdd(u32 code);

s32 getCardTitleGlyphBitmap(u8 *character) {
    return Krom2RawAdd(character[1] | (character[0] << 8));
}
