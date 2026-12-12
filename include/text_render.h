#ifndef TM3_TEXT_RENDER_H
#define TM3_TEXT_RENDER_H

#include "common.h"
#include "font_packets.h"

enum {
    TEXT_SEMITRANSPARENT = 1,
    TEXT_COLOR = 2,
    TEXT_CENTER_X = 4,
    TEXT_ALIGN_RIGHT = 8,
    TEXT_SHADOW = 0x10,
    TEXT_SHADOW_COLOR = 0x20,
    TEXT_CENTER_Y = 0x40
};

typedef struct {
    u8 reserved00[0x58];
    GpuTag orderingTable[0x800];
    u8 reserved2058[0x1DF38 - 0x2058];
    TextPacketBuffer text;
} TextFrame;

s32 drawGameText(const char *text, const GameFont *font, s32 x, s32 y,
                   TextFrame *frame, GpuTag *head, s32 flags, ...);

s32 drawTextLines(TextFrame *frame, GameFont *font, const char **lines, s32 count,
                  s32 x, s32 y, s32 flags);
void drawCenteredTextBlock(TextFrame *frame, GameFont *font, const char **lines,
                           s32 count, s32 centerY);
void drawBattleCenteredText(TextFrame *frame, GameFont *font, const char **lines, s32 count);

#endif
