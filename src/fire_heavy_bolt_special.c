#include "vehicle_weapons.h"
#include "vehicle_special_sound.h"
#include "entity_spawn.h"

/* Variant 5 (MR. GRIMM): fire high-damage unguided bolt (variant 18, damage 1000). */
void fireHeavyBoltSpecial(u8 *owner, s32 mode) {
    s16 position[4];
    Matrix transform;
    struct BattleVehicle *target = prepareWeaponAimTarget(mode, owner, &transform);

    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, position);
    spawnEntity(ENTITY_PROJECTILE, 0xF, 0x12, owner, target, position, &transform, mode);
    spawnVehicleSpecialSound((VehicleVitals *)owner, 0x4B0);
}
