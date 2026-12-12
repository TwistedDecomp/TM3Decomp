#include "entity_spawn.h"
#include "model_debris.h"
#include "map_effect.h"
#include "map_collision.h"
#include "psyq_matrix.h"

void updateModelDebris(ModelDebris *debris) {
    MapCollisionHit hit;
    EffectPosition endpoint, impact;
    u32 x, y, z;
    EffectPosition *next, *contact;
    s32 radius;
    s32 *translation = debris->motion.transform.t;

    advanceDebrisMotion(&debris->motion);
    if (debris->motion.collisionTicks > 0)
        return;

    next = &endpoint;
    debris->motion.collisionTicks = 4;
    setEffectPosition(next, translation[0], translation[1], translation[2]);
    if (traceMapSegment(&debris->motion.position, next, 0, &hit) == 1) {
        contact = &impact;
        radius = computeModelPartRadius(debris->part, debris->vertices);
        x = roundDebrisCoordinate(hit.position[0]);
        y = roundDebrisCoordinate(hit.position[1]);
        z = roundDebrisCoordinate(hit.position[2]);
        contact->x = x;
        contact->y = y;
        contact->z = z;
        spawnBurstParticle(contact, 0, (u32)radius << 1, mapMaterials[hit.material].surfaceKind, 0, BURST_DEFAULT_VOLUME);
        impact.y -= (u32)radius;
        spawnBurstParticle(contact, 2, (u32)radius << 1, mapMaterials[hit.material].surfaceKind, 0, BURST_SILENT);
        requestEntityRemoval(debris);
        return;
    }

    setEffectPosition(&debris->motion.position, endpoint.x, next->y, next->z);
    orthonormalizeFromForwardAxis(&debris->motion.transform);
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(debris)->position,
                      endpoint.x, endpoint.y, endpoint.z);
}
