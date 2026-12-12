#include "scaled_position.h"
#include "field_offset.h"
#include "projectile_tuning.h"
#include "contact_points.h"
#include "vehicle_projectile.h"
#include "entity_spawn.h"

/* The vehicle callback receives the same payload selected by collision dispatch. */
void applyMissileVehicleImpact(u8 *payload, u8 *hitVehicle) {
    VehicleEffect *projectile = (VehicleEffect *)payload;
    s32 impulse[4];
    s16 forward[3];
    s16 *direction = forward;
    s32 x, y, z;

    spawnBurstParticle(&projectile->current, 0, projectileImpactBurstSize[projectile->variant],
                       0, 0, BURST_DEFAULT_VOLUME);
    /* Forward transform column, followed by the unsigned impact impulse at +0x72. */
    x = READ_FIELD(payload, VehicleEffect, transform.m[2]);
    y = READ_FIELD(payload, VehicleEffect, transform.m[5]);
    z = READ_FIELD(payload, VehicleEffect, transform.m[8]);
    direction[0] = x;
    direction[1] = y;
    direction[2] = z;
    gteScaleVec16To32(impulse, READ_FIELD(payload, VehicleEffect, impactImpulse), direction);
    impulse[1] = impulse[1] - ((u32)projectileImpactLift[projectile->variant] << 12);
    applyContactImpulse(hitVehicle, impulse);
}
