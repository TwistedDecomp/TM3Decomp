#include "vehicle_weapons.h"

s32 isDetonableWeaponSelected(VehicleArsenal *arsenal) {
    s32 slot = arsenal->controls.selectedWeapon;

    if (slot == WEAPON_SLOT_REMOTE || slot == WEAPON_SLOT_RAIN || slot == WEAPON_SLOT_EYE
        || (slot == WEAPON_SLOT_SPECIAL && arsenal->slots[WEAPON_SLOT_SPECIAL].handler == (WeaponHandler)fireSweetToothSpecial))
        return 1;
    return 0;
}
