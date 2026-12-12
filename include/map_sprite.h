#ifndef TM3_MAP_SPRITE_H
#define TM3_MAP_SPRITE_H

#include "effect_position.h"
#include "map_sprite_appearance.h"

typedef struct {
    EffectPosition position;
    s8 frame, ticks;
    s16 width, height;
    u8 flip, variant;
    s16 growth;
    MapSpriteAppearance appearance;
} MapSprite;

void setMapSpriteFrame(MapSprite *sprite);

#endif
