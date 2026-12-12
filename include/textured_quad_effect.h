#ifndef TM3_TEXTURED_QUAD_EFFECT_H
#define TM3_TEXTURED_QUAD_EFFECT_H

#include "textured_quad.h"

typedef struct {
    MapSpawn placement;
    MapVertex corners[4];
    s16 blend;
    u8 mode, phaseStep;
    u32 color;
    const QuadTexture *texture;
} TexturedQuadPlacement;

typedef struct {
    MapVertex *corners;
    s16 width, height;
    s16 blend;
    u8 mode, phaseStep;
    s16 phase;
    u32 color;
    const QuadTexture *texture;
} QuadEffect;

void updateTexturedQuadPhase(QuadEffect *quad, const MapVertex *position);

#endif
