#include "vehicle_weapons.h"
#include "battle_vehicle.h"
#include "entity_spawn.h"

/* Variant 2 (CLUB KID): spawn entity kind 0x0F (GroundAreaEffect vortex). */
void spawnGroundVortexSpecial(u8 *p) {
    TransformVector *v = &((BattleVehicle *)p)->position;
    s16 buf[4];
    s32 h0 = v->x;
    s32 h1 = v->y;
    s32 h2 = v->z;
    s16 *bp = buf;

    buf[0] = h0;
    bp[1] = h1;
    bp[2] = h2;
    spawnEntity(ENTITY_GROUND_VORTEX, p, bp);
}
