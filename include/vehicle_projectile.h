#ifndef TM3_VEHICLE_PROJECTILE_H
#define TM3_VEHICLE_PROJECTILE_H

#include "entity_storage.h"
#include "effect_position.h"
#include "terrain_frames.h"

typedef struct VehicleEffect VehicleEffect;
typedef void ProjectileCallback(VehicleEffect *projectile);
typedef void ProjectileDraw(VehicleEffect *projectile, u32 *orderingTable, u8 **cursor,
                            u8 *limit, Matrix *view);
typedef void (*ProjectileVehicleImpact)(u8 *projectile, u8 *hitVehicle);
typedef void (*ProjectileSurfaceImpact)(u8 *projectile, s32 surfaceKind);

typedef struct ProjectileDefinition {
    s16 sound, soundParam, soundValue, pad06;
    ProjectileCallback *update;
    ProjectileDraw *draw;
    ProjectileCallback *destroy;
    ProjectileVehicleImpact onVehicleHit;
    ProjectileSurfaceImpact onSurfaceImpact;
} ProjectileDefinition;

extern ProjectileDefinition projectileDefinitions[24];

struct VehicleEffect {
    EffectPosition previous;
    s16 pad06;
    EffectPosition current;
    s16 pad0E;
    EffectPosition direction;
    u8 reserved16[0x44 - 0x16];
    s32 terrainMaterial;
    u8 reserved48[8];
    s32 terrainHit, stopAtTerrain;
    u8 *hitVehicle;
    u8 reserved5C[0x68 - 0x5C];
    u16 damage, initialContactRadius, turnLimit;
    u16 countdown;
    u16 speed, impactImpulse;
    Matrix transform;
    u32 age, duration;
    ProjectileDefinition *definition;
    u8 *owner;
    struct BattleVehicle *trackingTarget;
    EffectPosition left[8];
    s16 trailIndex;
    EffectPosition right[8];
    u16 trailRadius;
    EffectPosition top[8];
    u8 trailCount, trailInterval;
    u8 redStep, greenStep, blueStep;
    u8 trailMode;
    u16 initialSpread;
    s16 partIndex;
    u8 variant;
    u8 ownerSlot;
    u8 animationTicks, animationFrame;
    s16 sound, soundParam;
    u8 fullTurnStrength;
    u8 drawShadow;
    u8 field150, field151;
    u8 reserved152[2];
    TerrainFrameSet *sequence;
};

void applyMissileVehicleImpact(u8 *payload, u8 *hitVehicle);
void spawnMissileSurfaceBurst(u8 *payload, s32 surfaceKind);

void drawProjectileShadow(VehicleEffect *effect, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view);
void sampleProjectileTrail(VehicleEffect *effect);
void drawProjectileTrail(VehicleEffect *effect, u32 *orderingTable, u8 **cursor, u8 *limit);
void updateLateralTrackingProjectile(struct Entity *entity);
/* Kind 8 receives a generic entity payload from the lifecycle table. */
void updateProjectileFromDefinition(struct Entity *entity);
void destroyProjectileFromDefinition(struct Entity *entity);
void drawProjectileFromDefinition(struct Entity *entity, u32 *orderingTable,
                                  u8 **cursor, u8 *limit, Matrix *view);

ProjectileCallback updateHomingProjectile, updateRicochetProjectile, updateSteeringProjectile;
ProjectileCallback updateRingProjectile, updateAnimatedLateralProjectile, updatePatriotMissile;
ProjectileCallback updateGhostMissile, destroyRingProjectile, spawnProjectileFan;
ProjectileDraw drawMissileModel, drawRedCrossQuadProjectile, drawCrossQuadProjectile;
ProjectileDraw drawRicochetModel, drawMortarModel, drawRingProjectile;
ProjectileDraw drawTumblingProjectileModel, drawHeavyProjectileModel, drawFlowerPowerModel;

#endif
