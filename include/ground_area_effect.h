#ifndef TM3_GROUND_AREA_EFFECT_H
#define TM3_GROUND_AREA_EFFECT_H

#include "effect_matrix.h"
#include "effect_spawn_callbacks.h"
#include "entity_storage.h"

typedef struct {
    EffectMatrix matrix;
    u16 variant;
    u8 *owner;
    u32 field28;
} GroundEffect;

void castGroundEffectRays(GroundEffect *effect);

typedef struct {
    EffectMatrix matrix;
    s16 field20;
    u16 age, rotationY;
    u32 scale, rotationSpeed;
    u8 *owner;
    CollisionCornerGroup cornerEffects;
    s16 soundIndex, pitch, field4C;
    u32 color;
    s32 field54;
} GroundAreaEffect;

#endif
