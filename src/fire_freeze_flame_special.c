#include "vehicle_weapons.h"
#include "vehicle_special_sound.h"
#include "entity_spawn.h"
#include "entity_dispatch.h"

/* Variant 14 (DARKSIDE): fire Freeze missile (slot 3, variant 3) + 30-tick flame emitter (kind 0x13). */
void fireFreezeFlameSpecial(u8 *owner, s32 mode) {
    Matrix transform;
    s16 position[4];
    struct BattleVehicle *target = prepareWeaponAimTarget(mode, owner, &transform);

    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, position);
    spawnEntity(ENTITY_PROJECTILE, 3, 3, owner, target, position, &transform, mode);
    spawnEntity(ENTITY_FLAME_EMITTER, owner, 0x1E, 0xF);
    spawnVehicleSpecialSound((VehicleVitals *)owner, 0x514);
}
