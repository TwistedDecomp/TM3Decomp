#include "menu_battle_settings.h"
// @STATE: TRUE MATCH (cont.190) — REAL PsyQ 4.4 cc1psx (GNU C 2.8.1 SN32) + '-O2 -G 8', no recipes.
#include "cheat_codes.h"


s32 canChooseCpuAlly(void) {
    s32 r = 0;
    BattleState *menu = &menuBattleSettings;
    if (menu->viewportCount + menu->linked < 2) {
        r = 1;
    } else if (isCheatEnabled(CHEAT_MULTIPLAYER_CPU_ALLY) != 0) {
        r = 1;
    }
    return r;
}
