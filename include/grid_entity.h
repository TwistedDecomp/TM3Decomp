#ifndef TM3_GRID_ENTITY_H
#define TM3_GRID_ENTITY_H

#include "map_primitive.h"
#include "effect_matrix.h"
#include "effect_position.h"
#include "entity_storage.h"

typedef struct {
    u8 entityKind, reserved01[3];
    EffectPosition position;
    u16 recordSize;
    u16 movementRadius;
    u16 initialHitPoints;
    u16 speed, magnitude;
    EffectPosition rotationStep;
    u8 mode, primitiveCount;
    GouraudMapPrimitive primitives[0];
} GridEntityConfig;

typedef struct {
    EffectMatrix matrix;
    GridEntityConfig *config;
    s32 age;
    EffectPosition velocity;
    s16 hitPoints;
    EffectPosition initialPosition;
    s16 lowerHeight;
} GridEntity;

extern GridEntity *radarGridEntity;
GridEntity *getRadarGridEntity(void);
void randomizeGridDirection(EffectPosition *direction);
void spawnGridDestructionBurst(s16 x, s16 y, s16 z, s32 kind, s32 value);

#endif
