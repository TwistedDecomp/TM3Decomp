#include "cheat_codes.h"
#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 value, s32 lower, s32 upper, s32 step);

void updateCpuCarCountChoice(void) {
    s32 lower;

    if (menuBattleSettings.viewportCount + menuBattleSettings.linked != 1) {
        goto allow_zero;
    }
    if (isCheatEnabled(CHEAT_ALLOW_ZERO_CPU_CARS) != 0) {
        goto allow_zero;
    }
    lower = 1;
    goto update;

allow_zero:
    lower = 0;
update:
    menuBattleSettings.cpuCarCount = adjustMenuChoice(menuBattleSettings.cpuCarCount, lower,
        8 - (menuBattleSettings.viewportCount + menuBattleSettings.linked), 1);
}
