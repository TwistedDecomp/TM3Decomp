// @STATE: TRUE MATCH (cont.190g) — REAL PsyQ 4.4 cc1psx + '-O2 -G 0' (broad per-TU flag sweep).
#include "battle_state.h"
#include "player_menu.h"

extern const char *menuNoYesChoices[];

void drawDitherChoice(u8 *buffer, s32 labelEndX, s32 rowY) {
    drawMenuOptions(buffer, rowY, drawDitherChoice, 2, menuNoYesChoices, gBattleState.options.drawDither, 3, 0);
}
