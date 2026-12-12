#include "vehicle_projectile.h"
#include "entity_spawn.h"


void spawnFreezeSurfaceBurst(u8 *p, s32 q) {
    spawnBurstParticle(&((VehicleEffect *)p)->current, 0, 0x100, q, 0, BURST_DEFAULT_VOLUME);
}
