#include "card_title.h"

extern s32 PsyqStrlen(const s8 *text);
extern u8 *PsyqMemcpy(u8 *dst, u8 *src, s32 length);

void decodeCardTitleString(u8 *src, u8 *dst) {
    s32 high;
    if (looksLikeNarrowCardTitle((s8 *)src) == 0) {
        s32 i = 0;
        u8 *out = dst;
        for (; i < CARD_TITLE_BYTES; i += 2) {
            u8 *p = src + i;
            high = *p;
            if (high == 0) {
                *out = 0;
            } else {
                high <<= 8;
                *out = decodeCardTitleCharacter(high | p[1]);
            }
            out++;
        }
    } else {
        PsyqMemcpy(dst, src, PsyqStrlen((s8 *)src) + 1);
    }
}
