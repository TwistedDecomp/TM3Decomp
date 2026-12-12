#ifndef TM3_PARTICLE_EFFECT_H
#define TM3_PARTICLE_EFFECT_H

#include "effect_matrix.h"

typedef struct {
    EffectMatrix matrix;
    s32 velocity[3];
    s16 angularVelocity, angle;
} Particle;

typedef struct {
    u8 unused, size;
    u16 groundY;
    Particle particles[12];
    u32 color;
} ParticleEffect;

#endif
