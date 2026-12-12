#include "font_packets.h"

extern s32 PsyqToupper(s32 character);

s32 setProportionalGlyphSprite(HudSprite *sprite, const GameFont *font, s32 code) {
    s32 character = code & 0xFF;
    const GameFont *glyphBase;

    if (character == ' ') {
        return -(s32)font->spaceWidth;
    }
    character = PsyqToupper(character) & 0xFF;
    glyphBase = (const GameFont *)((const u8 *)font + (character - ' ') * sizeof(GlyphBounds));
    sprite->width = glyphBase->glyphs[0].right - glyphBase->glyphs[0].left + 1;
    sprite->height = glyphBase->glyphs[0].bottom - glyphBase->glyphs[0].top + 1;
    sprite->u = glyphBase->glyphs[0].left + font->u;
    sprite->v = glyphBase->glyphs[0].top + font->v;
    return glyphBase->glyphs[0].right - glyphBase->glyphs[0].left + font->spacing;
}
