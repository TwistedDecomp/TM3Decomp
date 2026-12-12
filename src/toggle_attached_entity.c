#include "vehicle_weapons.h"

struct Entity *ToggleAttachedEntity(u8 *owner, s32 mode) {
    VehicleArsenal *arsenal = (VehicleArsenal *)owner;

    if (arsenal->slots[WEAPON_SLOT_RAIN].active) {
        resolveProjectileImpact(arsenal->slots[WEAPON_SLOT_RAIN].active);
        arsenal->slots[WEAPON_SLOT_RAIN].active = 0;
    } else {
        arsenal->slots[WEAPON_SLOT_RAIN].active = spawnWeaponProjectile(owner, arsenal->controls.selectedWeapon, mode);
    }
    return arsenal->slots[WEAPON_SLOT_RAIN].active;
}
