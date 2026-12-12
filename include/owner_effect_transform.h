#ifndef TM3_OWNER_EFFECT_TRANSFORM_H
#define TM3_OWNER_EFFECT_TRANSFORM_H

#include "scaled_position.h"
#include "effect_position.h"
#include "vehicle_health.h"
#include "terrain_frames.h"
#include "transform_basis.h"

typedef struct {
    s32 words[4];
} OwnerMatrixHalf;

struct OwnerEffect {
    EffectPosition axis;
    s16 pad06;
    EffectPosition position;
    s16 pad0E;
    EffectPosition projected;
    s16 pad16;
    union {
        Matrix transform;
        OwnerMatrixHalf halves[2];
    } matrix;
    u8 *owner;
    s32 lifetime, field40, age, frame;
    TerrainFrameSet *textures;
};
typedef struct {
    EffectPosition axis;
    s16 pad6;
    EffectPosition position;
    s16 padE;
    EffectPosition projected;
    s16 pad16;
    u8 *owner;
    s32 lifetime, parameter, age;
} FlameEmitter;

#include "rounded_multiply.h"

s32 updateOwnerEffectTransform(struct OwnerEffect *effect);
s32 updateJitteredEffectTransform(FlameEmitter *effect);

static inline void readOwnerAxis(EffectPosition *out, const VehicleVitals *owner) {
    setEffectPosition(out, owner->transform.m[2], owner->transform.m[5],
                      owner->transform.m[8]);
}

#endif
