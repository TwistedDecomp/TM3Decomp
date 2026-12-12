#include "controller_legend.h"

void setMenuDisplayPosition(s32 x, s32 y) {
    GpuRect *front = &renderBuffers[0].hud.display.screen;
    GpuRect *back = &renderBuffers[1].hud.display.screen;

    front->x = x;
    front->y = y;
    front->width = 256;
    front->height = 256;
    back->x = x;
    back->y = y;
    back->width = 256;
    back->height = 256;
}
