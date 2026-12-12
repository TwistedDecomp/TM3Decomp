#include "pickup.h"
#include "weapon_slot.h"

s32 collectPowerAmmo(u8 *entity, Pickup *pickup) {
    return collectWeaponAmmo(entity, pickup, WEAPON_SLOT_POWER);
}
