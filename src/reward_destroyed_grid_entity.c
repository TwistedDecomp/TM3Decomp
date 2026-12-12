#include "vehicle_health.h"
#include "battle_vehicle.h"
#include "grid_entity.h"
#include "vehicle_weapons.h"
#include "entity_dispatch.h"

void rewardDestroyedGridEntity(GridEntity *trigger, VehicleVitals *vehicle) {
    if (trigger->hitPoints > 0) return;
    if (isBattleVehicleRegistered(vehicle) == 0) return;
    if (vehicle->mode != 1) return;
    ((VehicleArsenal *)vehicle)->slots[WEAPON_SLOT_SPECIAL].ammo = 8;
    applyVehicleDamage(vehicle, 0, 0u - vehicle->maxHealth, 0, 0);
    spawnEntity(ENTITY_TRACKED_SOUND, 0x20, 0);
}
