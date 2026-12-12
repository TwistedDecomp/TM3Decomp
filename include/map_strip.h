#ifndef TM3_MAP_STRIP_H
#define TM3_MAP_STRIP_H

#include "entity_storage.h"
#include "textured_quad.h"
#include "effect_position.h"

typedef struct {
    u8 *owner;
    Matrix orientation;
    EffectPosition start;
    u16 lifetime;
    EffectPosition end;
    u16 damage;
    EffectPosition previous;
    s16 stopped;
    EffectPosition velocity;
    s16 pad42;
    u32 age;
    s32 impactImpulse;
    s16 sound, pad4E;
} StripEffect;

extern u32 *stripOrderingTable;
extern u8 **stripPacketCursor;
extern u8 *stripPacketLimit;
extern const QuadTexture *stripTexture;

void drawSubdividedStrip(MapVertex *corners);

#endif
