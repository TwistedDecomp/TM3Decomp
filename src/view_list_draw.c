#include "psyq_matrix.h"
#include "terrain_background.h"
#include "frame_sync.h"
#include "battle_state.h"
#include "hud_frame.h"
#include "map_tile_draw.h"
#include "ordering_table.h"

/* Frame state shared with the neighbouring draw functions, declared here as small data. */
HudFrame *activeDrawFrame, *activeDisplayFrame;
s32 activeViewportOffset, viewTilePacketBudget, dynamicRenderDistance, frameSkipState;
extern s32 drawingPlayerIndex;
/* Defined in frame_sync.c. */
s32 orderingTableBucketCount;

extern void drawFrameOverlays(HudFrame *frame);

/*
 * Draw up to two player views into the current frame. Each view gets its own
 * run of ordering-table buckets and its own share of the tile packets, and is
 * linked to the player's two draw-environment packets.
 */
void drawActivePlayerViews(void) {
    GpuTag *firstBucket, *lastBucket;
    u8 *firstPacket, *packetLimit;
    s32 first, player, endView;

    if (frameSkipState)
        return;
    if (isViewportInActivePair(gBattleState.viewportCount - 1)) {
        drawFrameOverlays(activeDrawFrame);
        gpuLinkPacket(&activeDrawFrame->orderingTable.tags[0], &activeDisplayFrame->drawPacket.tag);
    }

    lastBucket = activeDrawFrame->orderingTable.tags - 1;
    packetLimit = (u8 *)activeDrawFrame->tilePackets;
    first = activeViewportOffset;
    endView = first + 2;
    {
        s32 excess = endView - gBattleState.viewportCount;

        /* The smaller of the two. */
        endView = (excess & (excess >> 31)) + gBattleState.viewportCount;
    }

    for (player = first; player < endView; player++) {
        firstBucket = lastBucket + 1;
        firstPacket = packetLimit;
        drawingPlayerIndex = player;
        lastBucket += orderingTableBucketCount;
        packetLimit += viewTilePacketBudget * sizeof(activeDrawFrame->tilePackets[0]);
        SetRotMatrix(&playerViews[player].view);
        SetTransMatrix(&playerViews[player].view);
        drawVehicleHud(activeDrawFrame, firstBucket, player);

        gpuLinkPacket(firstBucket, &activeDisplayFrame->players[player].drawPackets[1].tag);
        drawVisibleTerrainTiles((u32 *)firstBucket, firstPacket, orderingTableBucketCount, packetLimit,
                      dynamicRenderDistance, &playerViews[player]);

        drawTerrainBackground(lastBucket, &playerViews[player].view,
                      (*(u8 *)&activeDrawFrame->index + (player % 2) * 2) & 0xFF);
        gpuLinkPacket(lastBucket, &activeDisplayFrame->players[player].drawPackets[0].tag);
    }
}
