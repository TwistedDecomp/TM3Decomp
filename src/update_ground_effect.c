#include "entity_spawn.h"
#include "ground_area_effect.h"
#include "battle_vehicle.h"

void updateGroundEffect(GroundEffect *effect) {
    if (isBattleVehicleRegistered(effect->owner) == 0) {
        requestEntityRemoval(effect);
    }
}
