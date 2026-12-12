#include "vehicle_weapons.h"

void selectWeaponSlotIfEmpty(VehicleArsenal *arsenal, s32 slot) {
    s32 i;
    for (i = 0; i < WEAPON_SLOT_COUNT; i++) {
        if (arsenal->slots[i].ammo != 0)
            return;
    }
    arsenal->controls.selectedWeapon = slot;
    arsenal->slots[slot].cooldown = 0;
}
