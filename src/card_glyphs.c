#include "card_title.h"
#include "psyq_memory.h"
#include "draw_sync.h"
#include "gpu_image.h"

static inline void unpackPixelPair(u8 *dst, const u16 *glyph, s32 shift) {
    s32 pair;
    *dst = (*glyph >> shift) & 1;
    pair = *dst;
    if ((*glyph >> (shift - 1)) & 1) {
        pair |= 0x10;
    }
    *dst = pair;
}

s32 uploadCardTitleGlyphs(u8 *text, s16 x, s16 y) {
    s32 count = 0;
    s32 strip, column, row, shift;
    u32 offset;
    const u16 *glyph;
    u8 *dst;
    GpuRect rect;

    for (strip = 0; strip < 4; strip++) {
        memset(cardGlyphUploadBuffer, 0, sizeof(cardGlyphUploadBuffer));
        for (column = 0; column < 8; column++, text += 2) {
            if (!*text) {
                break;
            }
            count++;
            glyph = (const u16 *)getCardTitleGlyphBitmap(text);
            if (glyph == (const u16 *)-1) {
                continue;
            }

            row = 0;
            for (offset = column * 8; row < 15; row++, offset += 64) {
                dst = &cardGlyphUploadBuffer[offset];
                for (shift = 7; shift > 0; shift -= 2) {
                    unpackPixelPair(dst, glyph, shift);
                    dst++;
                }
                for (shift = 15; shift >= 9; shift -= 2) {
                    unpackPixelPair(dst, glyph, shift);
                    dst++;
                }
                glyph++;
            }
        }
        rect.x = x;
        rect.y = y + strip * 16;
        rect.width = 32;
        rect.height = 16;
        LoadImage(&rect, (u32 *)cardGlyphUploadBuffer);
        DrawSync(0);
    }
    return count;
}
