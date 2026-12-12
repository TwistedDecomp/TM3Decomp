#include "battle_state.h"
#include "link_state.h"

s32 sendCampaignRulesFromHost(BattleState *state) {
    s32 sendBytes, receiveBytes;
    s32 host = LINK_HOST;
    /* The last word sent is ending. The next block begins at advanceWorldAfterRound. */

    sendBytes = getLinkRole();
    if (sendBytes == host) {
        sendBytes = LINK_RULE_BLOCK_BYTES;
    } else {
        sendBytes = 0;
    }
    receiveBytes = getLinkRole();
    if (receiveBytes != host) {
        receiveBytes = LINK_RULE_BLOCK_BYTES;
    } else {
        receiveBytes = 0;
    }
    return transferLinkBlock(&state->sharedLives, sendBytes, &state->sharedLives, receiveBytes);
}
