#include "game_random.h"
#include "entity_spawn.h"
#include "polygon_debris.h"
#include "map_effect.h"
#include "map_collision.h"
#include "psyq_matrix.h"

void updatePolygonDebris(PolygonDebris *debris) {
    MapCollisionHit hit;
    EffectPosition endpoint, impact;
    /* Retail reserves eight more bytes of locals here and never touches them. */
    EffectPosition unused;
    u32 x, y, z;
    EffectPosition *next, *contact;
    s32 size;
    s32 *translation = debris->motion.transform.t;

    advanceDebrisMotion(&debris->motion);
    if (debris->motion.collisionTicks > 0)
        return;

    next = &endpoint;
    debris->motion.collisionTicks = 4;
    setEffectPosition(next, translation[0], translation[1], translation[2]);
    if (traceMapSegment(&debris->motion.position, next, 0, &hit) == 1) {
        contact = &impact;
        x = roundDebrisCoordinate(hit.position[0]);
        y = roundDebrisCoordinate(hit.position[1]);
        z = roundDebrisCoordinate(hit.position[2]);
        contact->x = x;
        contact->y = y;
        contact->z = z;
        size = (u32)debris->radius << 1;
        if (nextGameRandom() % 3 == 0) {
            s32 variant;
            if (!(nextGameRandom() & 1))
                variant = -1;
            else
                variant = -2;
            spawnBurstParticle(contact, 0, size, mapMaterials[hit.material].surfaceKind, 0, variant);
            impact.y -= (u32)(size >> 1);
        }
        if (nextGameRandom() % 4 == 0)
            spawnBurstParticle(&impact, 2, size, mapMaterials[hit.material].surfaceKind, 0, BURST_SILENT);
        requestEntityRemoval(debris);
        return;
    }

    setEffectPosition(&debris->motion.position, endpoint.x, next->y, next->z);
    orthonormalizeFromForwardAxis(&debris->motion.transform);
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(debris)->position,
                      endpoint.x, endpoint.y, endpoint.z);
}
