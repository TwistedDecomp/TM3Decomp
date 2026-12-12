#include "gpu_packet_init.h"
#include "menu_primitives.h"

void buildOffsetBlackTriangle(GouraudTriangle *source, FlatTriangle *shadow, s32 dx, s32 dy) {
    SetPolyF3((u8 *)shadow);
    shadow->red = 0;
    shadow->green = 0;
    shadow->blue = 0;
    shadow->xy[0] = (u16)source->vertex[0].screen.xy.x + dx;
    shadow->xy[1] = (u16)source->vertex[0].screen.xy.y + dy;
    shadow->xy[2] = (u16)source->vertex[1].screen.xy.x + dx;
    shadow->xy[3] = (u16)source->vertex[1].screen.xy.y + dy;
    shadow->xy[4] = (u16)source->vertex[2].screen.xy.x + dx;
    shadow->xy[5] = (u16)source->vertex[2].screen.xy.y + dy;
}
