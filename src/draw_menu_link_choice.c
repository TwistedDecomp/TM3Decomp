#include "player_menu.h"
#include "menu_battle_settings.h"

extern const char *menuNoYesChoices[];

void drawMenuLinkChoice(u8 *buffer, s32 labelEndX, s32 rowY);

void drawMenuLinkChoice(u8 *buffer, s32 labelEndX, s32 rowY) {
    drawMenuOptions(buffer, rowY, drawMenuLinkChoice, 2, menuNoYesChoices, menuBattleSettings.linked, 3, 0);
}
