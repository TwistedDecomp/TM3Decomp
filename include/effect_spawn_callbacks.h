#ifndef TM3_EFFECT_SPAWN_CALLBACKS_H
#define TM3_EFFECT_SPAWN_CALLBACKS_H

#include "effect_position.h"
#include "entity_list.h"

typedef struct {
    u8 kind, field1;
    s16 size;
    EffectPosition position;
    u16 recordSize;
    u8 sequence, duration, flags, pad;
    s16 width, height;
} SpriteEffectParameters;

void spawnScatteredRisingParticle(const EffectPosition *origin, s32 size);
void spawnRadialBurst(const EffectPosition *origin, s32 particleMode, s32 size, s8 duration,
                   s32 count, s32 particleSize, s32 variant, const EffectPosition *velocity,
                   s32 soundVolume);
s32 spawnCollisionCorners(CollisionCornerGroup *group, EffectPosition *origin, struct Entity *owner);

typedef struct {
    s32 radial, lift;
} RingImpulse;

extern RingImpulse burstRingImpulse, projectileRingImpulse;

s32 refreshVehicleEffect(u8 *owner, u8 *effect);
void spawnPairedEffects(u8 *effect, s32 variant);
void spawnOffsetEffects(u8 *owner, s32 variant);
void spawnRingAndBurst(u8 *effect, s32 variant);

#endif
