#include "vehicle_weapons.h"
#include "vehicle_special_sound.h"
#include "entity_spawn.h"

/* Variant 9 (ROADKILL): fire gravity-arced lateral-tracking blast projectile (variant 17, damage 700). */
void fireArcingBlastSpecial(u8 *owner, s32 mode) {
    s16 position[4];
    Matrix transform;
    struct BattleVehicle *target = prepareWeaponAimTarget(mode, owner, &transform);

    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, position);
    spawnEntity(ENTITY_PROJECTILE, 0xF, 0x11, owner, target, position, &transform, mode);
    spawnVehicleSpecialSound((VehicleVitals *)owner, 0x3E8);
}
