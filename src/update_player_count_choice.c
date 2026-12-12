// @STATE: TRUE MATCH (cont.190) — REAL PsyQ 4.4 cc1psx (GNU C 2.8.1 SN32) + '-O2 -G 8', no recipes.
#include "menu_battle_settings.h"


s32 adjustMenuChoice(s32, s32, s32, s32);

void updatePlayerCountChoice(void) {
    s32 r = getLocalPlayerChoiceLimit();
    menuBattleSettings.viewportCount = adjustMenuChoice(menuBattleSettings.viewportCount, 1, r, 1);
}
