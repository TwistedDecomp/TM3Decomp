#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32, s32, s32, s32);

void updateMenuLinkChoice(void) {
    BattleState *settings = &menuBattleSettings;

    if (settings->linked >= 2) {
        settings->linked = 1;
    }
    settings->linked = adjustMenuChoice(settings->linked, 0, 1, 1);
}
