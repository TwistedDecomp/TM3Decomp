#include "vehicle_weapons.h"
#include "weapon_runtime_tables.h"

void updateSpecialWeaponRegen(VehicleArsenal *arsenal) {
    if (arsenal->mode != 1)
        return;

    if ((u32)arsenal->slots[WEAPON_SLOT_SPECIAL].ammo < vehicleSpecialMaxAmmo[arsenal->variant]) {
        if (arsenal->specialRegenTimer >= arsenal->specialRegenInterval) {
            selectWeaponSlotIfEmpty(arsenal, WEAPON_SLOT_SPECIAL);
            arsenal->specialRegenTimer = 0;
            arsenal->slots[WEAPON_SLOT_SPECIAL].ammo++;
        } else {
            arsenal->specialRegenTimer++;
        }
    }
}
