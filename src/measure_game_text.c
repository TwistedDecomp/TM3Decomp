#include "font_packets.h"

extern s32 PsyqToupper(s32 character);

s32 measureGameText(const GameFont *font, const char *text) {
    const u8 *cursor = (const u8 *)text;
    s32 width = 0;
    s32 character;
    const GameFont *glyphBase;

    while (*cursor) {
        if (!font->proportional) {
            width += font->width;
        } else if (*cursor == ' ') {
            width += font->spaceWidth;
        } else {
            character = PsyqToupper(*cursor) & 0xFF;
            glyphBase = (const GameFont *)((const u8 *)font + (character - ' ') * sizeof(GlyphBounds));
            width += glyphBase->glyphs[0].right - glyphBase->glyphs[0].left + font->spacing;
        }
        ++cursor;
    }
    return width;
}
