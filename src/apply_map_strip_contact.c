#include "vehicle_health.h"
#include "effect_spawn_callbacks.h"
#include "map_strip.h"

s32 applyMapStripContact(struct Entity *vehicle, struct Entity *effect) {
    StripEffect *strip = (StripEffect *)effect;
    refreshVehicleEffect((u8 *)vehicle, 0);
    applyVehicleDamage((VehicleVitals *)vehicle, strip->owner, strip->damage, 0, 0);
    return 1;
}
