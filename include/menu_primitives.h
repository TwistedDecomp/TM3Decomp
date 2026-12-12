#ifndef TM3_MENU_PRIMITIVES_H
#define TM3_MENU_PRIMITIVES_H

#include "gouraud_packet.h"

typedef struct {
    u8 current[3], target[3];
    s32 step[3];
} MenuCornerColor;

extern MenuCornerColor menuCornerColors[4];

typedef struct {
    GpuTag tag;
    u8 red, green, blue, code;
    s16 xy[8];
} FlatQuad;

typedef struct {
    GpuTag tag;
    u8 red, green, blue, code;
    s16 xy[6];
} FlatTriangle;

void buildMenuQuadShadow(GouraudQuad *quad, FlatQuad *shadow, s16 dx, s16 dy);
typedef struct {
    u8 reserved[0x20BC8];
    GpuTag head;
    u8 reserved20bcc[0x20D44 - 0x20BCC];
    GouraudQuad bars[2];
    FlatQuad shadows[2];
    GouraudLine lines[4];
} MenuBuffer;

void drawMenuBar(MenuBuffer *buffer, s32 value, s32 unused, s32 y,
                   GouraudQuad *quad, FlatQuad *shadow);

#endif
