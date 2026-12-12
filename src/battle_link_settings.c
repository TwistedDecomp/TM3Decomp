#include "battle_state.h"
#include "link_state.h"

s32 exchangeLinkedBattleSettings(BattleState *state) {
    u32 role;
    u32 sendBytes, receiveBytes;
    s32 result, levelResult, countResult;
    s32 mode;
    s32 *characters;
    /* Eleven words from advanceWorldAfterRound through roundNeedsAssetReload. */

    sendBytes = getLinkRole() == LINK_HOST ? LINK_RULE_BLOCK_BYTES : 0;
    receiveBytes = getLinkRole() != LINK_HOST ? LINK_RULE_BLOCK_BYTES : 0;
    result = transferLinkBlock(&state->advanceWorldAfterRound, sendBytes, &state->advanceWorldAfterRound, receiveBytes);
    if (result != 1) goto failed;

    role = getLinkRole();
    sendBytes = (role ^ LINK_HOST) == 0;
    sendBytes *= sizeof(s32);
    receiveBytes = getLinkRole() != LINK_HOST ? 4 : 0;
    levelResult = transferLinkBlock(&state->level, sendBytes, &state->level, receiveBytes);
    if (levelResult != result) goto failed;

    role = getLinkRole();
    sendBytes = (role ^ LINK_HOST) == 0;
    sendBytes *= sizeof(s32);
    receiveBytes = getLinkRole() != LINK_HOST ? 4 : 0;
    countResult = transferLinkBlock(&state->cpuCarCount, sendBytes, &state->cpuCarCount, receiveBytes);
    if (countResult != levelResult) goto failed;

    mode = state->cpuSelectionRule;
    if (mode == CPU_CHOOSE_MANUALLY) {
        sendBytes = getLinkRole() == mode ? (u32)state->cpuCarCount * sizeof(*characters) : 0;
        receiveBytes = getLinkRole() != LINK_HOST ? (u32)state->cpuCarCount * sizeof(*characters) : 0;
        characters = &state->characters[state->viewportCount + state->linked];
        if (transferLinkBlock(characters, sendBytes, characters, receiveBytes) != 1) goto failed;
    }
    return 1;
failed:
    return 0;
}
