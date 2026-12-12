#include "font_data.h"
#include "hud_frame.h"
#include "hud_message_queue.h"
#include "text_render.h"

/* Display width and height set from the selected video mode. */
u16 viewportWidth = 0;
u16 viewportHeight = 0;

void drawHudMessagePanel(s32 player, HudFrame *frame, GpuTag *head) {
    s32 widest, visible;
    s32 i, width, y, line;

    if (player >= 4) {
        return;
    }
    if (!hudMessageQueues[player].count) {
        return;
    }
    visible = widest = 0;
    for (i = 0; i < hudMessageQueues[player].count; i++) {
        width = measureGameText(&hudSmallFont, hudMessageQueues[player].messages[i]);
        if (width + 108 < viewportWidth - 16) {
            visible++;
            if (width > widest) {
                widest = width;
            }
        }
    }
    if (!visible) {
        return;
    }

    frame->players[player].messages.width = widest + 4;
    frame->players[player].messages.height = visible * (hudSmallFont.lineHeight + 2) + 2;
    frame->players[player].messages.lines[0].x1 = frame->players[player].messages.width + 2;
    frame->players[player].messages.lines[1].x0 = frame->players[player].messages.width + 102;
    frame->players[player].messages.lines[2].x1 = frame->players[player].messages.width + 2;
    frame->players[player].messages.lines[1].y1 = frame->players[player].messages.height + 2;
    frame->players[player].messages.lines[2].y0 = frame->players[player].messages.height + 14;
    frame->players[player].messages.lines[3].y1 = frame->players[player].messages.height + 2;

    y = 16;
    for (i = 0; i < hudMessageQueues[player].count; i++) {
        char *message = hudMessageQueues[player].messages[i];
        width = measureGameText(&hudSmallFont, message);
        if (width + 108 < viewportWidth - 16) {
            drawGameText(message, &hudSmallFont, 104, y, (TextFrame *)frame, head,
                          0x12, 128, 128, 128, 1, 1);
            y += hudSmallFont.lineHeight + 2;
        }
    }

    for (line = 0; line < 4; line++) {
        gpuLinkPacket(head, &frame->players[player].messages.lines[line].tag);
    }
    gpuLinkPacket(head, &frame->players[player].messages.tileTag);
}
