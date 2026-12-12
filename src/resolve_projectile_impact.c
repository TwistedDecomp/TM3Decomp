#include "entity_spawn.h"
#include "map_effect.h"
#include "vehicle_projectile.h"

void resolveProjectileImpact(struct Entity *entity) {
    VehicleEffect *projectile = (VehicleEffect *)entity;
    u8 *vehicle = projectile->hitVehicle;
    if (vehicle) {
        ProjectileVehicleImpact onHit = projectile->definition->onVehicleHit;
        if (!onHit)
            goto finish;
        onHit((u8 *)projectile, vehicle);
    } else {
        ProjectileSurfaceImpact onImpact = projectile->definition->onSurfaceImpact;
        if (onImpact) {
            s32 surfaceKind;
            if ((u32)projectile->terrainMaterial >= 10)
                projectile->terrainMaterial = 0;
            surfaceKind = mapMaterials[projectile->terrainMaterial].surfaceKind;
            projectile->definition->onSurfaceImpact((u8 *)projectile, surfaceKind);
        }
    }
finish:
    if (projectile->trailMode == 1)
        projectile->countdown = 30;
    else
        requestEntityRemoval(projectile);
}
