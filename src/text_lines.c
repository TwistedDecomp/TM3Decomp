#include "text_render.h"
#include "map_settings.h"

s32 textBrightness = 0;

s32 drawTextLines(TextFrame *renderBuffer, GameFont *font, const char **lines, s32 lineCount,
                  s32 x, s32 y, s32 flags) {
    s32 i;
    MapSettings *settings = activeMapSettings;
    s32 red = settings->textColor[0];
    s32 green = settings->textColor[1];
    s32 blue = settings->textColor[2];

    if (flags & 2) {
        red = (textBrightness * red) >> 12;
        green = (textBrightness * green) >> 12;
        blue = (textBrightness * blue) >> 12;
    }
    for (i = 0; i < lineCount; i++) {
        u32 height;
        if (lines[i]) {
            drawGameText(lines[i], font, x, y, renderBuffer, renderBuffer->orderingTable,
                          flags | 0x12, red, green, blue, 2, 2);
        }
        height = font->lineHeight;
        y += height + (height >> 1);
    }
    return y;
}
