#include "text_render.h"
#include "link_state.h"
#include "font_data.h"
#include "battle_state.h"
#include "hud_frame.h"

#include "battle_sync_warning.h"

void drawBattleOverlay(HudFrame *frame) {
    s32 active = getLinkRole();

    if (active && gBattleState.linked && gBattleState.syncError) {
        BattleSyncWarning timeSync = timeSyncWarning;
        BattleSyncWarning randomSync = randomSyncWarning;
        drawBattleCenteredText((TextFrame *)frame, &largeTextFont.font,
                      gBattleState.syncError == 1 ? timeSync.lines : randomSync.lines, 3);
        gpuLinkPacket(&frame->orderingTable.tags[0], &frame->battlePackets[0].tag);
        gpuLinkPacket(&frame->orderingTable.tags[0], &frame->battlePackets[1].tag);
        gpuLinkPacket(&frame->orderingTable.tags[0], &frame->battlePackets[2].tag);
    } else {
        switch (gBattleState.eliminationMode) {
        case 0:
            drawBattleMessages((u8 *)frame);
            break;
        case 1:
            drawRoundSummaryHud(frame);
            break;
        }
    }
}
