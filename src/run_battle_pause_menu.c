#include "frame_sync.h"
#include "battle_state.h"
#include "draw_sync.h"
#include "link_state.h"
#include "pause_menu.h"

s32 runBattlePauseMenu(RenderBuffer **frameBuffer, s32 remoteRequest) {
    s32 ret;

    clearFrameSyncCallbacks();
    if (gBattleState.linked != 0) {
        configureLinkWait(LINK_WAIT_VBLANK, 2);
    }
    if (gBattleState.requestingPlayer == 0) {
        gBattleState.requestingPlayer = 1;
    }
    DrawSync(0);
    ret = runPauseMenu(frameBuffer, gBattleState.requestingPlayer - 1, remoteRequest);
    DrawSync(0);
    gBattleState.requestingPlayer = 0;
    if (gBattleState.linked != 0) {
        configureLinkWait(LINK_WAIT_COUNTER, &verticalBlankCount, 5);
    }
    initializeFrameSyncCallbacks();
    return ret;
}
