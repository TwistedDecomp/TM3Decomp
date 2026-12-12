#include "menu_battle_settings.h"

extern s32 adjustMenuChoice(s32 value, s32 minimum, s32 maximum, s32 wrap);

void updateMatchEndMode(void) {
    BattleState *state = &menuBattleSettings, *update;
    s32 mode = state->matchEndMode;
    if (mode == MATCH_LIMIT_PLAYER_WINS) {
        if (state->matchEndLimit == 0) {
            state->matchEndLimit = 1;
        }
    }
    update = &menuBattleSettings;
    update->matchEndMode = adjustMenuChoice(update->matchEndMode, MATCH_LIMIT_COMPLETED_ROUNDS, MATCH_LIMIT_PLAYER_WINS, 1);
}
