#include "vehicle_projectile.h"
#include "vehicle_weapons.h"
#include "battle_vehicle.h"

void destroyProjectileFromDefinition(struct Entity *entity) {
    VehicleEffect *projectile = (VehicleEffect *)entity;
    VehicleArsenal *owner = (VehicleArsenal *)projectile->owner;
    ProjectileCallback *destroy;

    if (isBattleVehicleRegistered(owner))
        owner->slots[projectile->ownerSlot].active = 0;
    destroy = projectile->definition->destroy;
    if (destroy)
        destroy((VehicleEffect *)entity);
}
