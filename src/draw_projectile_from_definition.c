#include "vehicle_projectile.h"

void drawProjectileFromDefinition(struct Entity *entity, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view) {
    VehicleEffect *projectile = (VehicleEffect *)entity;
    projectile->definition->draw(projectile, orderingTable, cursor, limit, view);
}
