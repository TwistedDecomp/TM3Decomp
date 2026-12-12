#include "vehicle_weapons.h"
#include "effect_position.h"

struct Entity *spawnWeaponProjectile(u8 *owner, s32 index, s32 mode) {
    EffectOffset position;
    Matrix transform;
    struct BattleVehicle *target = prepareWeaponAimTarget(mode, owner, &transform);
    WeaponSlot *slots;

    getVehicleWeaponMountPosition(owner, WEAPON_MOUNT_CENTER, &position);
    slots = ((VehicleArsenal *)owner)->slots;
    return spawnEntity(ENTITY_PROJECTILE, index, slots[index].variant, owner,
                         target, &position, &transform, mode);
}
