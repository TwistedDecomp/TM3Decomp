#ifndef TM3_ENTITY_SPAWN_H
#define TM3_ENTITY_SPAWN_H

#include "common.h"

typedef struct {
    s16 m[9];
    s32 t[3];
} Matrix;

void orthonormalizeFromForwardAxis(Matrix *matrix);
void orthonormalizeRotationColumns(Matrix *matrix, s32 primary, s32 secondary);

struct Entity;
struct BattleVehicle;

struct BattleVehicle *selectVehicleAimTarget(struct BattleVehicle *source, const Matrix *aim);

struct BattleVehicle *prepareWeaponAimTarget(s32 mode, u8 *owner, Matrix *transform);
enum { WEAPON_MOUNT_LEFT, WEAPON_MOUNT_RIGHT, WEAPON_MOUNT_CENTER };
void getVehicleWeaponMountPosition(u8 *owner, s32 index, void *position);
enum { BURST_SILENT = -2, BURST_DEFAULT_VOLUME = -1 };
struct Entity *spawnBurstParticle(const void *position, s32 frameSet, s32 size, s32 variant,
                                 const void *velocity, s32 soundVolume);
enum EntityKind {
    ENTITY_VEHICLE = 0,
    ENTITY_BULLET = 1,
    ENTITY_PICKUP = 2,
    ENTITY_MAP_TRANSITION = 3,
    ENTITY_BURST_PARTICLE = 4,
    ENTITY_PARTICLE_TRIANGLES = 5,
    ENTITY_SPRITE_EFFECT = 6,
    ENTITY_VEHICLE_TRANSFORM_TRIGGER = 7,
    ENTITY_PROJECTILE = 8,
    ENTITY_MOVING_RING = 9,
    ENTITY_GROUND_EFFECT = 10,
    ENTITY_TEXTURED_QUAD = 11,
    ENTITY_DELAYED_CALLBACK = 12,
    ENTITY_MODEL_DEBRIS = 13,
    ENTITY_POLYGON_DEBRIS = 14,
    ENTITY_GROUND_VORTEX = 15,
    ENTITY_COLLISION_CORNER = 16,
    ENTITY_MOVING_EFFECT = 17,
    ENTITY_ANIMATED_EFFECT = 18,
    ENTITY_FLAME_EMITTER = 19,
    ENTITY_MAP_STRIP = 20,
    ENTITY_WHEEL_TRAIL_QUAD = 21,
    ENTITY_TRACKED_SOUND = 22,
    ENTITY_GRID_ENTITY = 23,
    ENTITY_TEXTURED_RIBBON = 24,
    ENTITY_ROTATING_QUAD = 25,
    ENTITY_MAP_SPRITE = 26,
    ENTITY_MOVING_MAP_SPRITE = 27,
    ENTITY_FALLING_MAP_SPRITE = 28,
    ENTITY_TRAVELING_QUAD = 29,
    ENTITY_TRAVELING_QUAD_EMITTER = 30,
    ENTITY_KIND_COUNT
};

struct Entity *spawnEntity(s32 kind, ...);
void requestEntityRemoval(void *payload);

struct Entity *fireSweetToothSpecial(u8 *entity, s32 kind);
struct Entity *spawnWeaponProjectile(u8 *owner, s32 slot, s32 mode);
void spawnBurstAndTriangleEffects(s16 *position);
void resolveProjectileImpact(struct Entity *entity);

#endif
