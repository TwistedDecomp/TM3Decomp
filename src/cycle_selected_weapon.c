#include "vehicle_weapons.h"

void cycleSelectedWeapon(VehicleArsenal *arsenal, s32 direction) {
    s32 cooldown = arsenal->slots[arsenal->controls.selectedWeapon].cooldown;
    s32 remaining;

    stepSelectedWeaponSlot(arsenal, direction);
    remaining = WEAPON_SLOT_COUNT - 1;
    while (arsenal->slots[arsenal->controls.selectedWeapon].ammo == 0 && remaining != 0) {
        stepSelectedWeaponSlot(arsenal, direction);
        remaining--;
    }
    arsenal->slots[arsenal->controls.selectedWeapon].cooldown = cooldown;
}
