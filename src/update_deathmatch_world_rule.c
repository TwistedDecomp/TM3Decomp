#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 value, s32 minimum, s32 maximum, s32 wrap);

void updateDeathmatchWorldRule(void) {
    BattleState *state = &menuBattleSettings;
    state->advanceWorldAfterRound = adjustMenuChoice(state->advanceWorldAfterRound, 0, 1, 1);
}
