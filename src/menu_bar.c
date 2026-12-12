#include "menu_primitives.h"

void drawMenuBar(MenuBuffer *buffer, s32 value, s32 unused, s32 y,
                   GouraudQuad *quad, FlatQuad *shadow) {
    enum { BAR_LEFT = 160 };
    s32 scaled = (u32)value << 7;
    s32 left = BAR_LEFT;
    u32 top = (u32)y - 2;
    s32 right = BAR_LEFT + scaled / 16;
    u32 bottom = top + 12;

    quad->vertex[0].screen.xy.x = left;
    quad->vertex[0].screen.xy.y = top;
    quad->vertex[1].screen.xy.x = right;
    quad->vertex[1].screen.xy.y = top;
    quad->vertex[2].screen.xy.x = left;
    quad->vertex[2].screen.xy.y = bottom;
    quad->vertex[3].screen.xy.x = right;
    quad->vertex[3].screen.xy.y = bottom;

    buildMenuQuadShadow(quad, shadow, 2, 2);
    shadow->code |= 2;
    gpuLinkPacket(&buffer->head, &quad->tag);
    gpuLinkPacket(&buffer->head, &shadow->tag);
}
