#include "text_render.h"
#include "map_settings.h"


void drawCenteredTextBlock(TextFrame *renderBuffer, GameFont *font, const char **lines,
                   s32 lineCount, s32 centerY) {
    s32 i;

    if (lineCount & 1) {
        u32 height = font->lineHeight;
        centerY -= (height >> 1) + (lineCount / 2) * (height + (height >> 1));
    } else {
        s32 halfCount = lineCount / 2;
        u32 height = font->lineHeight;
        centerY -= halfCount * (height + (height >> 1)) - (height >> 2);
    }

    for (i = 0; i < lineCount; i++) {
        u32 height;
        if (lines[i]) {
            MapSettings *settings = activeMapSettings;
            drawGameText(lines[i], font, 160, centerY, renderBuffer, renderBuffer->orderingTable,
                          0x16, settings->textColor[0], settings->textColor[1],
                          settings->textColor[2], 2, 2);
        }
        height = font->lineHeight;
        centerY += height + (height >> 1);
    }
}
