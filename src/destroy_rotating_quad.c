#include "rotating_quad.h"

extern u8 overlayTintRed;
extern u8 overlayTintGreen;
extern u8 overlayTintBlue;
extern s32 overlayTintIndex;

void destroyRotatingQuad(RotatingQuad *quad) {
    s32 i;

    for (i = 0; i < ROTATING_QUAD_LINKS; i++) {
        if (quad->links[i] != 0) {
            requestEntityRemoval(quad->links[i]);
        }
    }
    if (quad->attachedSound != 0) {
        requestEntityRemoval(quad->attachedSound);
    }
    if (quad->owner == 0) {
        overlayTintRed = 0xFF;
        overlayTintGreen = 0xFF;
        overlayTintBlue = 0xFF;
        overlayTintIndex = 0;
    }
}
