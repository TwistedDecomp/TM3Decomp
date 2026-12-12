#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 a, s32 b, s32 c, s32 d);

void updateDifficultyChoice(void) {
    BattleState *menu = &menuBattleSettings;
    menu->difficulty = adjustMenuChoice(menu->difficulty, 0, 2, 1);
}
