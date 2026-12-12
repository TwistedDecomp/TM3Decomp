#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 a, s32 b, s32 c, s32 d);

void updateGameTypeChoice(void) {
    BattleState *menu = &menuBattleSettings;
    menu->eliminationMode = adjustMenuChoice(menu->eliminationMode, 0, 1, 1);
}
