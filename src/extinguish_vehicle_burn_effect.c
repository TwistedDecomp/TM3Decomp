#include "vehicle_health.h"
#include "effect_position.h"

void extinguishVehicleBurnEffect(VehicleVitals *vehicle) {
    EffectPosition position;
    EffectPosition *out;
    s32 *source;
    struct Entity *effect = vehicle->burnEffect;

    if (effect != 0) {
        vehicle->burnActive = 0;
        requestEntityRemoval(vehicle->burnEffect);
        out = &position;
        source = vehicle->transform.t;
        setEffectPosition(out, source[0], source[1], source[2]);
        spawnBurstParticle(out, 2, 200, 0, 0, BURST_SILENT);
    }
}
