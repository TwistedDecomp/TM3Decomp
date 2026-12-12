#include "vehicle_projectile.h"


void updateGhostMissile(VehicleEffect *missile) {
    updateHomingProjectile(missile);
    missile->terrainHit = 0;
}
