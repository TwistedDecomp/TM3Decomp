#include "vehicle_health.h"
#include "actor_update.h"
#include "entity_spawn.h"
#include "battle_vehicle.h"
#include "heap_block.h"
#include "vehicle_collision_history.h"
#include "vehicle_lunge.h"

void destroyVehicleEntity(VehicleCollisionHistory *owner) {
    VehicleCollisionRecord *record;

    releaseActorControlResources((ActorUpdate *)owner);
    vehicleDestructionNoop(&owner->vehicle);
    if (owner->vehicle.character == 6) {
        LungeHit *hit = ((LungingVehicle *)owner)->hits;
        while (hit) {
            LungeHit *next = hit->next;
            freeHeapBlock(hit);
            hit = next;
        }
    }

    record = owner->collisions;
    while (record) {
        VehicleCollisionRecord *next = record->next;
        freeHeapBlock(record);
        record = next;
    }
    if (owner->vehicle.burnEffect)
        requestEntityRemoval(owner->vehicle.burnEffect);
    unregisterBattleVehicle((BattleVehicle *)owner);
}
