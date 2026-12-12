#ifndef TM3_TRAVELING_QUAD_H
#define TM3_TRAVELING_QUAD_H

#include "entity_storage.h"
#include "textured_quad.h"

typedef struct {
    void *owner;
    Matrix matrix;
    EffectPosition previous;
    u16 lifetime;
    EffectPosition position;
    u16 width;
    EffectPosition direction;
    u16 height;
    s32 impactStrength;
    s32 strengthStep;
    u32 age;
    u16 initialExtent;
    u32 fadeStep;
    u32 color;
    const QuadTexture *texture;
} TravelingQuad;

#endif
