#include "player_menu.h"
#include "menu_primitives.h"

void linkMenuLines(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    s32 i;

    for (i = 0; i < 4; i++) {
        gpuLinkPacket(&((MenuBuffer *)renderBuffer)->head, &((MenuBuffer *)renderBuffer)->lines[i].tag);
    }
}
