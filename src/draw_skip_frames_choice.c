// @STATE: TRUE MATCH (cont.190g) — REAL PsyQ 4.4 cc1psx + '-O2 -G 0' (broad per-TU flag sweep).
#include "player_menu.h"
#include "menu_battle_settings.h"

extern const char *menuNoYesChoices[];

void drawSkipFramesChoice(u8 *buffer, s32 labelEndX, s32 rowY) {
    drawMenuOptions(buffer, rowY, drawSkipFramesChoice, 2, menuNoYesChoices, menuBattleSettings.options.skipDisplayFrames, 3, 0);
}
