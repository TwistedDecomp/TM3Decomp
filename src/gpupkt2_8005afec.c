#include "gpu_draw_mode.h"

void SetDrawTPage(DrawModePacket *packet, s32 drawToDisplay, s32 dither, s32 texturePage) {
    packet->length = 1;
    packet->command = drawModeCommand(drawToDisplay, dither, texturePage);
}
