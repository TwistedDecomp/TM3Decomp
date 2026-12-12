#include "vehicle_weapons.h"
#include "vehicle_projectile.h"
#include "vehicle_special_sound.h"
#include "entity_spawn.h"

/* Variant 10 (SPECTRE): fire wall-phasing homing missile (variant 15, damage 400). */
struct Entity *fireGhostMissileSpecial(u8 *owner, s32 mode) {
    s16 position[4];
    Matrix transform;
    struct Entity *spawned;
    struct BattleVehicle *target = prepareWeaponAimTarget(mode, owner, &transform);

    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, position);
    spawned = spawnEntity(ENTITY_PROJECTILE, 0xF, 0xF, owner, target, position, &transform, mode);
    if (spawned) {
        ((VehicleEffect *)spawned)->stopAtTerrain = 0;
    }
    return spawnVehicleSpecialSound((VehicleVitals *)owner, 0x4B0);
}
