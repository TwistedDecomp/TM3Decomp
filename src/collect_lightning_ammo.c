#include "pickup.h"
#include "weapon_slot.h"

s32 collectLightningAmmo(u8 *entity, Pickup *pickup) {
    return collectWeaponAmmo(entity, pickup, WEAPON_SLOT_LIGHTNING);
}
