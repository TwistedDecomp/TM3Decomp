#ifndef TM3_MOVING_EFFECT_H
#define TM3_MOVING_EFFECT_H

#include "entity_storage.h"
#include "effect_position.h"
#include "terrain_frames.h"

typedef struct {
    Matrix transform;
    EffectPosition previous;
    s16 pad26;
    EffectPosition current;
    s16 mapEntryDamage;
    EffectPosition direction;
    s16 pad36;
    s32 field38;
    u16 frame, frameTicks;
    TerrainFrameSet *sequence;
} MovingEffect;

#endif
