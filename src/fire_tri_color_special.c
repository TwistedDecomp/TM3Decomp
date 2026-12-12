#include "vehicle_weapons.h"
#include "vehicle_special_sound.h"
#include "projectile_tuning.h"
#include "entity_spawn.h"


void fireTriColorSpecial(u8 *owner, s32 mode) {
    s16 position[4];
    Matrix transform;
    struct BattleVehicle *target = prepareWeaponAimTarget(mode, owner, &transform);

    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, position);

    projectileTrailRed[0xE] = 0xB4;
    projectileTrailGreen[0xE] = 0xB4;
    projectileTrailBlue[0xE] = 0xB4;
    spawnEntity(ENTITY_PROJECTILE, 0xF, 0xE, owner, target, position, &transform, mode);

    projectileTrailRed[0xE] = 0xFF;
    projectileTrailGreen[0xE] = 0;
    projectileTrailBlue[0xE] = 0;
    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_LEFT, position);
    spawnEntity(ENTITY_PROJECTILE, 0xF, 0xE, owner, target, position, &transform, mode);

    projectileTrailRed[0xE] = 0;
    projectileTrailGreen[0xE] = 0;
    projectileTrailBlue[0xE] = 0xFF;
    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_RIGHT, position);
    spawnEntity(ENTITY_PROJECTILE, 0xF, 0xE, owner, target, position, &transform, mode);

    spawnVehicleSpecialSound((VehicleVitals *)owner, 0x4B0);
}
