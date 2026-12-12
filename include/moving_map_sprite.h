#ifndef TM3_MOVING_MAP_SPRITE_H
#define TM3_MOVING_MAP_SPRITE_H

#include "effect_position.h"
#include "map_sprite_appearance.h"

typedef struct {
    EffectPosition position;
    s8 frame, ticks;
    EffectPosition velocity;
    u8 growing, pad0F;
    s16 width, height;
    u8 flip, variant, pad16[2];
    MapSpriteAppearance appearance;
} MovingMapSprite;

void setMovingMapSpriteFrame(MovingMapSprite *sprite);

#endif
