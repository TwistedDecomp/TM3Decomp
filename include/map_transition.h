#ifndef TM3_MAP_TRANSITION_H
#define TM3_MAP_TRANSITION_H

#include "entity_storage.h"
#include "tile_map.h"
#include "effect_matrix.h"

typedef struct {
    MapEntry *entry;
    s16 state, emissionInterval;
    EffectMatrix current;
    Matrix target;
    u32 age;
    union {
        struct {
            u16 angle;
            u8 rotating, translating;
        } fields;
        u32 word;
    } motion;
    s32 angularSpeed;
    u32 speed;
    u16 primitive, pad5A;
} MapTransition;

#endif
