#include "card_title.h"


u8 decodeCardTitleCharacter(s32 code) {
    s32 i;

    if ((code >> 8) == 0x81) {
        for (i = 0; i < 32; i++) {
            if (code == cardTitlePunctuation[i]) {
                if (i < 16)
                    return ' ' + i;
                if (i < 23)
                    return ':' + (i - 16);
                if (i < 29)
                    goto brackets;
                return '{' + (i - 29);
            }
        }
        return 0;
    } else {
        u32 low = (u8)code;
        if (low < 0x60) {
            return '0' + (u8)(code - 0x4f);
        }
        if (low < 0x81) {
            return 'A' + (u8)(code - 0x60);
        }
        return 'a' + (u8)(code - 0x81);
    }
brackets:
    return '[' + (i - 23);
}
