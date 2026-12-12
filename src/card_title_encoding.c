#include "psyq_ctype.h"
#include "card_title.h"

extern s32 PsyqStrlen(const s8 *text);

s32 looksLikeNarrowCardTitle(s8 *text) {
    s32 score = 0;
    s32 length = PsyqStrlen(text);
    u8 *p;

    if (length > CARD_TITLE_BYTES) {
        length = CARD_TITLE_BYTES;
    }
    for (p = (u8 *)text; p < (u8 *)text + length; p++) {
        s32 c = *p;
        if (!isprint(c)) {
            return 0;
        }
        if ((u32)(c - 'A') < 26 || (u32)(c - 'a') < 26 || (u32)(c - '0') < 10) {
            score++;
        }
        if (*p == 0x82 || *p == 0x60) {
            score--;
        }
    }
    return score >= 4;
}
