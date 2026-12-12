#include "frame_sync.h"
#include "font_data.h"
#include "controller_legend.h"
#include "viewport_layout.h"
#include "battle_state.h"
#include "hud_frame.h"
#include "text_render.h"

/* Small data: the active tint packet and the viewport height. */
s32 overlayTintIndex = 0;
u16 viewportHeight;
/* Tint colour: red, green, blue. */
extern u8 overlayTintRGB[3];
extern char hudReplayLabel[];
extern const char demoPressStartText[];

#define LAYOUT_PACKET_COUNT() \
    (viewportLayoutTables[gBattleState.viewportCount - 1] \
         ->layouts[gBattleState.layoutIndex[gBattleState.viewportCount - 1]].packetCount)

#define setPacketColor(packet, r, g, b) \
    ((packet)->red = (r), (packet)->green = (g), (packet)->blue = (b))

/*
 * Finish a frame's ordering table: the battle overlay, a blinking caption in
 * playback modes 1 and 2, the packets of the current split-screen layout, and
 * the screen tint when one is active.
 */
void drawFrameOverlays(HudFrame *frame) {
    s32 i;
    if (gBattleState.battleMode) {
        drawActiveMenu((RenderBuffer *)frame);
    }
    drawBattleOverlay(frame);

    if (((u32)verticalBlankCount >> 6) & 1) {
        if (gBattleState.playbackMode == 2) {
            drawGameText(hudReplayLabel, &menuTextFont.font, 160, viewportHeight - 30,
                          (TextFrame *)frame, frame->orderingTable.tags, 0x16, 128, 128, 128, 3, 2);
        }
        if (gBattleState.playbackMode == 1 && !gBattleState.battleMode) {
            drawGameText(demoPressStartText, &menuTextFont.font, 160, 108,
                          (TextFrame *)frame, frame->orderingTable.tags, 0x16, 128, 128, 128, 3, 2);
        }
    }
    for (i = 0; i < LAYOUT_PACKET_COUNT(); ++i) {
        gpuLinkPacket(&frame->orderingTable.tags[0], &frame->layoutPackets[i].tag);
    }
    if (overlayTintIndex) {
        /* The packet index is read again for each colour byte. */
        setPacketColor(&frame->tintPackets[overlayTintIndex], overlayTintRGB[0], overlayTintRGB[1], overlayTintRGB[2]);
        gpuLinkPacket(&frame->orderingTable.tags[0], &frame->tintPackets[overlayTintIndex].tag);
        gpuLinkPacket(&frame->orderingTable.tags[0], &frame->tintCommand.tag);
    }
}
