#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 a, s32 b, s32 c, s32 d);

void updateSkipFramesChoice(void) {
    BattleState *menu = &menuBattleSettings;
    menu->options.skipDisplayFrames = adjustMenuChoice(menu->options.skipDisplayFrames, 0, 1, 1);
}
