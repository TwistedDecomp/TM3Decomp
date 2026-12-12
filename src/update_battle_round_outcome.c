#include "battle_state.h"

void updateBattleRoundOutcome(void) {
    BattleState *battle = &gBattleState;
    if (battle->roundOutcomeEnabled) {
        switch (battle->eliminationMode) {
        case 0:
            updateCampaignRound();
            break;
        case 1:
            updateEliminationRound();
            break;
        }
    }
}
