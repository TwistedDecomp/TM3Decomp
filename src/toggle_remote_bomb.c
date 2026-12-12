#include "entity_spawn.h"
#include "vehicle_weapons.h"
#include "vehicle_health.h"

struct Entity *toggleRemoteBomb(u8 *owner, s32 mode) {
    VehicleArsenal *arsenal = (VehicleArsenal *)owner;
    VehicleVitals *vehicle = (VehicleVitals *)owner;
    EffectPosition position;

    if (arsenal->slots[WEAPON_SLOT_REMOTE].active) {
        requestEntityRemoval(arsenal->slots[WEAPON_SLOT_REMOTE].active);
        arsenal->slots[WEAPON_SLOT_REMOTE].active = 0;
    } else {
        position.x = (vehicle->contacts[5].transformed.x + vehicle->contacts[4].transformed.x) / 2;
        position.y = (vehicle->contacts[5].transformed.y + vehicle->contacts[4].transformed.y) / 2;
        position.z = (vehicle->contacts[5].transformed.z + vehicle->contacts[4].transformed.z) / 2;
        arsenal->slots[WEAPON_SLOT_REMOTE].active = spawnEntity(
            arsenal->slots[WEAPON_SLOT_REMOTE].entityKind, arsenal->slots[WEAPON_SLOT_REMOTE].variant,
            owner, &position);
    }
    return arsenal->slots[WEAPON_SLOT_REMOTE].active;
}
