#ifndef TM3_SPRITE_EFFECT_H
#define TM3_SPRITE_EFFECT_H

#include "effect_position.h"
#include "terrain_frames.h"

typedef struct {
    EffectPosition position;
    u8 frameTicks, duration, ticks, elapsed;
    u8 fieldA, attachmentKind, flags, fieldD;
    s16 width, height;
    u8 red, green, blue, frame;
    TerrainFrameSet *sequence;
} SpriteEffect;

#endif
