#ifndef TM3_PAUSE_MENU_H
#define TM3_PAUSE_MENU_H

#include "controller_legend.h"

s32 runBattlePauseMenu(RenderBuffer **frameBuffer, s32 remoteRequest);
s32 runPauseMenu(RenderBuffer **frameBuffer, s32 player, s32 remoteRequest);

#endif
