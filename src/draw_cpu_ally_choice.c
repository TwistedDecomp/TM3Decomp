// @STATE: TRUE MATCH (cont.190g) — REAL PsyQ 4.4 cc1psx + '-O2 -G 0' (broad per-TU flag sweep).
#include "menu_battle_settings.h"
#include "player_menu.h"

extern const char *menuNoYesChoices[];

s32 canChooseCpuAlly(void);
void drawCpuAllyChoice(u8 *buffer, s32 labelEndX, s32 rowY) {
    s32 r = canChooseCpuAlly();
    drawMenuOptions(buffer, rowY, drawCpuAllyChoice, 2, menuNoYesChoices, menuBattleSettings.additionalPlayers, 3, r == 0);
}
