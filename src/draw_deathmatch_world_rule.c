#include "menu_battle_settings.h"
#include "player_menu.h"

extern const char *chosenWorldChoices[];

void drawDeathmatchWorldRule(u8 *buffer, s32 labelEndX, s32 rowY) {
    drawMenuOptions(buffer, rowY, drawDeathmatchWorldRule, 2, chosenWorldChoices, menuBattleSettings.advanceWorldAfterRound, 3, 0);
}
