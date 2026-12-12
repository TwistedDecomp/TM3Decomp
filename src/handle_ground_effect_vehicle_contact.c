#include "entity_spawn.h"
#include "ground_area_effect.h"

s32 handleGroundEffectVehicleContact(u8 *vehicle, GroundEffect *effect) {
    if (effect->owner != vehicle) {
        if (effect->variant == 0) {
            requestEntityRemoval(effect);
        }
    }
    return 1;
}
