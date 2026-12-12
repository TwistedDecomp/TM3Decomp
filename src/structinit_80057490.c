#include "gpu_environment.h"

DisplayEnv *SetDefDispEnv(DisplayEnv *p, s32 x, s32 y, s32 width, s32 height) {
    p->display.x = x;
    p->display.y = y;
    p->display.width = width;
    p->screen.x = 0;
    p->screen.y = 0;
    p->screen.width = 0;
    p->screen.height = 0;
    p->isrgb24 = 0;
    p->isinter = 0;
    p->pad1 = 0;
    p->pad0 = 0;
    p->display.height = height;
    return p;
}
