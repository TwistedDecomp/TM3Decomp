#ifndef TM3_MENU_LABEL_DRAW_H
#define TM3_MENU_LABEL_DRAW_H

#include "controller_legend.h"

void drawMenuLabel(const char *label, s32 x, s32 y, s32 index, s32 selected,
                   u16 mask, s32 enabled, const GameFont *font, RenderBuffer *frame);

#endif
