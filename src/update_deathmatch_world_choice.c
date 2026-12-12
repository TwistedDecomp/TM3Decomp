#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 a, s32 b, s32 c, s32 d);

void updateDeathmatchWorldChoice(void) {
    BattleState *menu = &menuBattleSettings;
    menu->level = adjustMenuChoice(menu->level, 0, 7, 1);
}
