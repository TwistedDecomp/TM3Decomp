#include "controller_output.h"
#include "vehicle_weapons.h"
#include "weapon_runtime_tables.h"

void fireSelectedWeapon(VehicleArsenal *entity, s32 kind) {
    s32 index = entity->controls.selectedWeapon;

    if (index >= WEAPON_SLOT_SPECIAL) {
        entity->slots[index].cooldown = ((u32)vehicleSpecialCooldowns[entity->variant] * 30 + 0x800) >> 12;
    } else {
        entity->slots[index].cooldown = ((u32)weaponSlotCooldowns[index] * 30 + 0x800) >> 12;
    }
    entity->slots[entity->controls.selectedWeapon].handler((u8 *)entity, kind);

    if (entity->controls.selectedWeapon == WEAPON_SLOT_SPECIAL && entity->mode == 1) {
        triggerPlayerRumble(entity->player, entity->variant + 22);
    }
    if (!isDetonableWeaponSelected(entity)) {
        consumeWeaponAmmo(entity, entity->controls.selectedWeapon);
    }
}
