#include "rotating_quad.h"

s32 findReusableRibbonSlot(RotatingQuad *quad) {
    s32 empty = -1;
    s32 i = 0;
    do {
        RibbonEffect *link = quad->links[i];
        if (link == 0) {
            empty = i;
        } else if (link->target == 0) {
            return i;
        }
        i++;
    } while (i < ROTATING_QUAD_LINKS);
    return empty;
}
