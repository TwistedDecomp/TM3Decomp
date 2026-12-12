#ifndef TM3_RIBBON_EFFECT_H
#define TM3_RIBBON_EFFECT_H

#include "tile_map.h"

typedef struct {
    Matrix transform;
    u8 reserved20[0x20];
    struct Entity *owner, *target;
    EffectPosition start;
    s16 pad4E;
    EffectPosition end;
    s16 pad56;
    u16 pointCount;
    u16 contactDamage;
    u32 age;
    MapVertex points[16];
} RibbonEffect;

s32 updateRibbonPath(RibbonEffect *effect);

#endif
