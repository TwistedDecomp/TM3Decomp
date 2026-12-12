#include "menu_battle_settings.h"
#include "player_menu.h"

extern const char *matchCountChoices[];

void drawMatchEndMode(u8 *buffer, s32 labelEndX, s32 rowY) {
    drawMenuOptions(buffer, rowY, drawMatchEndMode, 2, matchCountChoices, menuBattleSettings.matchEndMode, 3, 0);
}
