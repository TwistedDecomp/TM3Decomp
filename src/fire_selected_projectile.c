#include "vehicle_weapons.h"

struct Entity *fireSelectedProjectile(u8 *owner, s32 mode) {
    VehicleArsenal *arsenal = (VehicleArsenal *)owner;
    return spawnWeaponProjectile(owner, arsenal->controls.selectedWeapon, mode);
}
