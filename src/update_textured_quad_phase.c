#include "player_view.h"
#include "textured_quad_effect.h"

extern s32 drawingPlayerIndex;

void updateTexturedQuadPhase(QuadEffect *quad, const MapVertex *position) {
    s16 current = quad->phase;
    u16 next = (u16)quad->phase;
    s32 dx, dz, difference;

    if (current == 0) {
        s32 sign;
        PlayerView *views = playerViews;
        const PlayerView *view = &views[drawingPlayerIndex];
        dx = (u32)position->x - view->position.x;
        dz = (u32)position->z - view->position.z;
        sign = dx >> 31;
        dx = dx ^ sign;
        dx = (u32)dx - sign;
        sign = dz >> 31;
        dz = dz ^ sign;
        dz = (u32)dz - sign;
        /* Approximate distance as max(dx, dz) + min(dx, dz) / 2. */
        difference = (u32)dx - dz;
        difference = difference & (difference >> 31);
        dx = (u32)dx - difference;
        dx += (u32)((s32)((u32)difference + dz) / 2);
        quad->phase = dx;
    } else {
        next = next + quad->phaseStep;
        quad->phase = next;
        if ((s16)next >= 0x1001) {
            quad->phase = (s16)next - 0x1000;
        }
    }
}
