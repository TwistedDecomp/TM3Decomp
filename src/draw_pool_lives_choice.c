// @STATE: TRUE MATCH (cont.190g) — REAL PsyQ 4.4 cc1psx + '-O2 -G 0' (broad per-TU flag sweep).
#include "menu_battle_settings.h"
#include "player_menu.h"

extern const char *menuNoYesChoices[];

s32 canPoolTournamentLives(void);
void drawPoolLivesChoice(u8 *buffer, s32 labelEndX, s32 rowY) {
    s32 r = canPoolTournamentLives();
    drawMenuOptions(buffer, rowY, drawPoolLivesChoice, 2, menuNoYesChoices, menuBattleSettings.sharedLives, 3, r == 0);
}
