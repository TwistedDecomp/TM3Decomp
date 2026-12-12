#include "gpu_packet_init.h"
#include "menu_primitives.h"

void buildMenuQuadShadow(GouraudQuad *source, FlatQuad *shadow, s16 dx, s16 dy) {
    SetPolyF4((u8 *)shadow);
    SetSemiTrans(shadow, 1);
    shadow->red = 0;
    shadow->green = 0;
    shadow->blue = 0;
    shadow->xy[0] = (u16)source->vertex[0].screen.xy.x + dx;
    shadow->xy[1] = (u16)source->vertex[0].screen.xy.y + dy;
    shadow->xy[2] = (u16)source->vertex[1].screen.xy.x + dx;
    shadow->xy[3] = (u16)source->vertex[1].screen.xy.y + dy;
    shadow->xy[4] = (u16)source->vertex[2].screen.xy.x + dx;
    shadow->xy[5] = (u16)source->vertex[2].screen.xy.y + dy;
    shadow->xy[6] = (u16)source->vertex[3].screen.xy.x + dx;
    shadow->xy[7] = (u16)source->vertex[3].screen.xy.y + dy;
}
