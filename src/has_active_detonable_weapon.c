#include "vehicle_weapons.h"

s32 hasActiveDetonableWeapon(VehicleArsenal *arsenal) {
    s32 selected = arsenal->controls.selectedWeapon;
    WeaponSlot *slots = arsenal->slots;

    if (slots[selected].active && isDetonableWeaponSelected(arsenal))
        return 1;
    return 0;
}
