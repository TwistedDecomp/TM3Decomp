#include "battle_state.h"

s32 exchangeLinkRulesForBattleMode(BattleState *state) {
    switch (state->eliminationMode) {
    case 0: return sendCampaignRulesFromHost(state);
    case 1: return exchangeLinkedBattleSettings(state);
    }
    return 1;
}
