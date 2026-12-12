#include "vehicle_weapons.h"
#include "vehicle_special_sound.h"
#include "entity_spawn.h"

/* Variant 4 (FLOWER POWER): fire spinning homing projectile (variant 21, damage 340). */
void fireSpinningHomingSpecial(u8 *owner, s32 mode) {
    s16 position[4];
    Matrix transform;
    struct BattleVehicle *target = prepareWeaponAimTarget(mode, owner, &transform);

    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, position);
    spawnEntity(ENTITY_PROJECTILE, 0xF, 0x15, owner, target, position, &transform, mode);
    spawnVehicleSpecialSound((VehicleVitals *)owner, 0x4B0);
}
