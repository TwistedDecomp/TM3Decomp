#include "hud_message_queue.h"
#include "battle_state.h"
extern const char playerLostMatchText[];

void announcePlayerMatchLoss(s32 player, s32 viewport) {
    if (gBattleState.roundOutcomeEnabled && player < gBattleState.playerCount) {
        queueHudMessage(viewport, playerLostMatchText);
    }
}
