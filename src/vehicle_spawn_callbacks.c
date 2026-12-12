#include "vehicle_weapons.h"
#include "psyq_matrix.h"
#include "vehicle_special_sound.h"
#include "animated_effect.h"
#include "entity_spawn.h"

extern EffectOffset vehicleSpawnEffectOffset;

struct Entity *fireQuadVolleySpecial(u8 *owner, s32 mode) {
    EffectOffset position, rotated;
    EffectOffset offset = vehicleSpawnEffectOffset;
    Matrix transform;
    struct BattleVehicle *target;
    EffectOffset *rotatedOffset;

    target = prepareWeaponAimTarget(mode, owner, &transform);
    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, &position);
    rotatedOffset = &rotated;
    ApplyMatrixSV(&((VehicleVitals *)owner)->transform, (const TransformAxis *)&offset, (TransformAxis *)rotatedOffset);
    addEffectPosition(&rotatedOffset->position, &position.position);
    spawnEntity(ENTITY_PROJECTILE, 3, 3, owner, target, &rotated, &transform, mode);
    spawnEntity(ENTITY_PROJECTILE, 15, 19, owner, target, &position, &transform, mode);
    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_LEFT, &position);
    spawnEntity(ENTITY_PROJECTILE, 15, 20, owner, target, &position, &transform, mode);
    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_RIGHT, &position);
    spawnEntity(ENTITY_PROJECTILE, 15, 20, owner, target, &position, &transform, mode);
    return spawnVehicleSpecialSound((VehicleVitals *)owner, 1200);
}

struct Entity *fireTripleSpreadSpecial(u8 *owner, s32 mode) {
    EffectOffset position, rotated;
    EffectOffset offset = vehicleSpawnEffectOffset;
    Matrix transform;
    struct BattleVehicle *target;
    EffectOffset *rotatedOffset;

    target = prepareWeaponAimTarget(mode, owner, &transform);
    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, &position);
    rotatedOffset = &rotated;
    ApplyMatrixSV(&((VehicleVitals *)owner)->transform, (const TransformAxis *)&offset, (TransformAxis *)rotatedOffset);
    addEffectPosition(&rotatedOffset->position, &position.position);
    spawnEntity(ENTITY_PROJECTILE, 15, 22, owner, target, &position, &transform, mode);
    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_LEFT, &position);
    spawnEntity(ENTITY_PROJECTILE, 15, 22, owner, target, &position, &transform, mode);
    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_RIGHT, &position);
    spawnEntity(ENTITY_PROJECTILE, 15, 23, owner, target, &position, &transform, mode);
    return spawnVehicleSpecialSound((VehicleVitals *)owner, 1200);
}
