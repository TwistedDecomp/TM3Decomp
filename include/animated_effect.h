#ifndef TM3_ANIMATED_EFFECT_H
#define TM3_ANIMATED_EFFECT_H

#include "effect_position.h"
#include "terrain_frames.h"

typedef struct {
    struct Entity *owner;
    EffectPosition previous;
    u16 duration;
    EffectPosition current;
    u16 contactDamage;
    EffectOffset offset;
    s32 age;
    u16 frame, frameTicks, ticksPerFrame;
    s16 pad26;
    u16 width, height, field2C, extent;
    TerrainFrameSet *sequence;
} AnimatedEffect;

void drawFlatQuad(EffectOffset *vertices, u32 color, u32 *orderingTable, u8 **cursor,
                  s32 blend, u8 *limit, s32 depthBias);

#endif
