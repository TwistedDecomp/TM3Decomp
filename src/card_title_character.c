#include "card_title.h"

static inline s32 punctuationCode(u8 c, u32 offset) {
    const u16 *table = cardTitlePunctuation;
    s32 character = c;
    offset += 31;
    return table[character - offset];
}

s32 encodeCardTitleCharacter(u8 c) {
    s32 group = 0;
    u8 punctuationOffset = 0;

    if ((u8)(c - ' ') < 16) {
        punctuationOffset = 1;
    } else if ((u8)(c - '0') < 10) {
        group = 0;
    } else if ((u8)(c - ':') < 7) {
        punctuationOffset = 11;
    } else if ((u8)(c - 'A') < 26) {
        group = 1;
    } else if ((u8)(c - '[') < 6) {
        punctuationOffset = 37;
    } else if ((u8)(c - 'a') < 26) {
        group = 2;
    } else if ((u8)(c - '{') < 4) {
        punctuationOffset = 63;
    } else {
        return 0;
    }

    if (!punctuationOffset) {
        const CardTitleCharacterRange *base = cardTitleCharacterRanges;
        const CardTitleCharacterRange *range = base + group;
        return range->wideBase + c - range->asciiBase;
    }
    return punctuationCode(c, punctuationOffset);
}
