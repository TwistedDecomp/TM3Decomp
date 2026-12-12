#include "cheat_codes.h"
#include "vehicle_weapons.h"

void consumeWeaponAmmo(VehicleArsenal *arsenal, s32 index) {
    if (arsenal->mode == 1 && !isCheatEnabled(CHEAT_UNLIMITED_AMMO)) {
        s32 remaining = (u16)arsenal->slots[index].ammo - 1;
        arsenal->slots[index].ammo = remaining;
        if (arsenal->controls.selectedWeapon == index && (s16)remaining == 0) {
            cycleSelectedWeapon(arsenal, 1);
        }
    }
}
