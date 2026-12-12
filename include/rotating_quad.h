#ifndef TM3_ROTATING_QUAD_H
#define TM3_ROTATING_QUAD_H

#include "battle_vehicle.h"
#include "entity_storage.h"
#include "effect_matrix.h"
#include "terrain_frames.h"

#include "ribbon_effect.h"

enum { ROTATING_QUAD_LINKS = 16 };

typedef struct {
    BattleVehicle *owner;
    struct Entity *attachedSound;
    EffectMatrix matrix;
    RibbonEffect *links[ROTATING_QUAD_LINKS];
    s32 lifetime, age, range, impulseY, ribbonDamage;
    MapVertex corners[4];
    u16 linkCount, angle, frame, frameTicks;
    TerrainFrameSet *textures;
} RotatingQuad;

s32 findReusableRibbonSlot(RotatingQuad *quad);
RibbonEffect *findRibbonForVehicle(RotatingQuad *quad, BattleVehicle *target, s32 *slot);

#endif
