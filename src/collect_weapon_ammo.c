#include "pickup.h"
#include "vehicle_weapons.h"

s32 collectWeaponAmmo(u8 *entity, Pickup *pickup, s32 index) {
    VehicleArsenal *arsenal = (VehicleArsenal *)entity;
    if (arsenal->mode == 1) {
        WeaponDefinition *definitions = weaponDefinitions;
        WeaponDefinition *definition = &definitions[index];
        s32 room = definition->capacity - arsenal->slots[index].ammo;
        s32 excess;

        if (room <= 0) {
            return 0;
        }
        selectWeaponSlotIfEmpty(arsenal, index);
        /* Add the smaller of the pickup amount and the remaining capacity. */
        excess = pickup->amount - room;
        arsenal->slots[index].ammo += (excess & (excess >> 31)) + room;
    }
    return 1;
}
