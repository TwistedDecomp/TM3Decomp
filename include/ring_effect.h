#ifndef TM3_RING_EFFECT_H
#define TM3_RING_EFFECT_H

#include "entity_storage.h"
#include "entity_list.h"
#include "effect_matrix.h"
#include "effect_position.h"
#include "textured_quad.h"

typedef struct { s16 x, z; } RingPoint;

typedef struct {
    /* 0x00 */ RingPoint points[32];
    /* 0x80 */ u16 age;
    /* 0x82 */ s16 extent;
    /* 0x84 */ s32 colorStep;
    /* 0x88 */ s32 duration;
    /* 0x8C */ u16 height;
    s16 radiusScale;
    /* 0x90 */ s16 earlyGrowth;
    /* 0x92 */ s16 lateGrowth;
    /* 0x94 */ s32 radialImpulse, liftImpulse, damage;
    /* 0xA0 */ s32 playerHit[16];
    /* 0xE0 */ struct Entity *owner;
    /* 0xE4 */ CollisionCornerGroup corners;
    /* 0xF8 */ s32 hitMode;
    /* 0xFC */ EffectPosition velocity;
    /* 0x102 */ s16 moving;
    /* 0x104 */ s16 soundIndex, pitch, affectsOwner;
    u8 pad10A[2];
    /* 0x10C */ s32 color;
    /* 0x110 */ const QuadTexture *texture;
    /* 0x114 */ EffectMatrix matrix;
} MovingAreaEffect;

#endif
