#include "text_render.h"


void drawBattleCenteredText(TextFrame *renderBuffer, GameFont *font, const char **lines, s32 lineCount) {
    drawCenteredTextBlock(renderBuffer, font, lines, lineCount, 120);
}
