#ifndef TM3_CARD_PACKET_STORAGE_H
#define TM3_CARD_PACKET_STORAGE_H

#include "card_icon.h"
#include "gpu_draw_mode.h"

typedef union {
    CardIconQuad textured;
    FlatQuad flat;
} CardSlotPacket;

typedef struct {
    GpuTag tag;
    u8 red, green, blue, code;
    s16 x, y;
    u8 u, v;
    u16 clut;
    s16 width, height;
} CardSprite;

typedef union {
    struct {
        CardSprite sprite;
        union {
            DrawModePacket packet;
            GpuTag tag;
        } mode;
    } textured;
    FlatQuad flat;
} CardGridPacket;

#endif
