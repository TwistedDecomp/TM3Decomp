#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 value, s32 minimum, s32 maximum, s32 wrap);

void updateMatchEndLimit(void) {
    BattleState *state = &menuBattleSettings;
    state->matchEndLimit = adjustMenuChoice(state->matchEndLimit, state->matchEndMode == MATCH_LIMIT_PLAYER_WINS, 99, 1);
}
