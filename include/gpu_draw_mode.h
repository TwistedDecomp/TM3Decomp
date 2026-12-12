#ifndef TM3_GPU_DRAW_MODE_H
#define TM3_GPU_DRAW_MODE_H

#include "common.h"

typedef struct {
    u8 tag[3];
    u8 length;
    u32 command;
} DrawModePacket;

#define _get_mode(dfe, dtd, tpage) \
    (0xe1000000u | ((dtd) ? 0x200 : 0) | ((dfe) ? 0x400 : 0) | ((tpage) & 0x9ff))

#define setDrawTPage(packet, dfe, dtd, tpage) \
    (packet)->length = 1, ((u32 *)(packet))[1] = _get_mode(dfe, dtd, tpage)

void SetDrawTPage(DrawModePacket *packet, s32 drawToDisplay, s32 dither, s32 texturePage);

static inline u32 drawModeCommand(s32 drawToDisplay, s32 dither, s32 texturePage) {
    return 0xe1000000u | (dither ? 0x200 : 0) |
           (drawToDisplay ? 0x400 : 0) | (texturePage & 0x9ff);
}

u32 get_mode(s32 drawToDisplay, s32 dither, s32 texturePage);

#endif
