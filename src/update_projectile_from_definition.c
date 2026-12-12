#include "vehicle_projectile.h"

void updateProjectileFromDefinition(struct Entity *entity) {
    VehicleEffect *projectile = (VehicleEffect *)entity;
    projectile->definition->update(projectile);
}
