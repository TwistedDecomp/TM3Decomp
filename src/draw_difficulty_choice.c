// @STATE: TRUE MATCH (cont.190g) — REAL PsyQ 4.4 cc1psx + '-O2 -G 0' (broad per-TU flag sweep).
#include "menu_battle_settings.h"
#include "player_menu.h"

extern const char *difficultyChoices[];

void drawDifficultyChoice(u8 *buffer, s32 labelEndX, s32 rowY) {
    drawMenuOptions(buffer, rowY, drawDifficultyChoice, 3, difficultyChoices, menuBattleSettings.difficulty, 0, 0);
}
