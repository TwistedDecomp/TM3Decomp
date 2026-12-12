#include "vehicle_projectile.h"
#include "entity_spawn.h"

#include "effect_spawn_callbacks.h"

void applyNapalmVehicleContact(u8 *p, u8 *owner) {
    spawnBurstParticle(&((VehicleEffect *)p)->current, 0, 0x100, 0, 0, BURST_DEFAULT_VOLUME);
    refreshVehicleEffect(owner, 0);
}
