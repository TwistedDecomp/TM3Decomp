#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 value, s32 minimum, s32 maximum, s32 wrap);

void updateCpuSelectionRule(void) {
    BattleState *state = &menuBattleSettings;
    state->cpuSelectionRule = adjustMenuChoice(state->cpuSelectionRule, CPU_CHOOSE_ONCE, CPU_CHOOSE_MANUALLY, 1);
}
