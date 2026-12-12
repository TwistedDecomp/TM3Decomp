#ifndef TM3_FALLING_MAP_SPRITE_H
#define TM3_FALLING_MAP_SPRITE_H

#include "effect_position.h"
#include "map_sprite_appearance.h"

typedef struct {
    EffectPosition position;
    s8 frame, ticks;
    EffectPosition velocity;
    s16 height;
    EffectPosition previous;
    s16 width;
    u8 pad18[2];
    u8 flip, variant;
    MapSpriteAppearance appearance;
} FallingMapSprite;

void setFallingMapSpriteFrame(FallingMapSprite *sprite);

#endif
