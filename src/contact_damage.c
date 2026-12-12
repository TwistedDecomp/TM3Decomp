#include "gte_vector.h"
#include "entity_spawn.h"
#include "impact_positions.h"
#include "bullet_flight.h"
#include "grid_entity.h"
#include "vehicle_projectile.h"

extern void rewardDestroyedGridEntity(GridEntity *trigger, VehicleVitals *vehicle);

/* Contact is measured from the two entity headers, using the target's radius. */
#define WITHIN_CONTACT_RADIUS(source, target) ({ \
    TransformVector delta; \
    EffectPosition origin, other; \
    EffectPosition *from = &origin, *to = &other; \
    s32 radius; \
    TransformVector *vector; \
    copyPosition(from, (struct Entity *)(source)); \
    copyPosition(to, (struct Entity *)(target)); \
    radius = ((EntityHeader *)(target))[-1].collisionRadius; \
    vector = &delta; \
    subtractPositions(vector, from, to); \
    gteVecLength(&vector->x) < radius; \
})

static inline s32 limitedDamage(s32 remaining, s32 damage) {
    s32 difference = remaining - damage;
    return (difference & (difference >> 31)) + damage;
}

s32 applyVariableContactDamage(VehicleEffect *source, GridEntity *target) {
    if (target->hitPoints == 255 || !WITHIN_CONTACT_RADIUS(source, target))
        return 0;

    target->hitPoints -= limitedDamage(target->hitPoints, source->damage);
    requestEntityRemoval(source);
    rewardDestroyedGridEntity(target, (VehicleVitals *)source->owner);
    return 1;
}

s32 applyFixedContactDamage(BulletFlight *source, GridEntity *target) {
    if (target->hitPoints == 255 || !WITHIN_CONTACT_RADIUS(source, target))
        return 0;

    target->hitPoints -= limitedDamage(target->hitPoints, 10);
    rewardDestroyedGridEntity(target, source->source);
    requestEntityRemoval(source);
    return 1;
}
