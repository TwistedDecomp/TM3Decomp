#include "projectile_tuning.h"
#include "vehicle_projectile.h"


void spawnMissileSurfaceBurst(u8 *payload, s32 surfaceKind) {
    VehicleEffect *projectile = (VehicleEffect *)payload;
    u16 *base = projectileImpactBurstSize;
    u16 size = base[projectile->variant];
    spawnBurstParticle(&projectile->current, 0, size, surfaceKind, 0, BURST_DEFAULT_VOLUME);
}
