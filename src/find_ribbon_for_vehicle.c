#include "rotating_quad.h"

RibbonEffect *findRibbonForVehicle(RotatingQuad *quad, BattleVehicle *target, s32 *out) {
    s32 i = 0;
    do {
        RibbonEffect *link = ((RibbonEffect *volatile *)quad->links)[i];
        if (link != 0 && link->target == (struct Entity *)target) {
            *out = i;
            return ((RibbonEffect *volatile *)quad->links)[i];
        }
        i++;
    } while (i < ROTATING_QUAD_LINKS);
    return 0;
}
