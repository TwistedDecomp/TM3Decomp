#include "vehicle_weapons.h"

void stepSelectedWeaponSlot(VehicleArsenal *arsenal, s32 direction) {
    s32 next = arsenal->controls.selectedWeapon + direction;

    arsenal->controls.selectedWeapon = next;
    if (next >= WEAPON_SLOT_COUNT) {
        arsenal->controls.selectedWeapon = WEAPON_SLOT_FIRE;
    } else if (next < 0) {
        arsenal->controls.selectedWeapon = WEAPON_SLOT_SPECIAL;
    }
}
