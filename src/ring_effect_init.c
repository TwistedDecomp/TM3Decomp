#include "tracked_sound.h"
#include "ring_effect.h"
#include "entity_spawn_args.h"
#include "effect_spawn_callbacks.h"
#include "identity_rotation.h"
#include "gte_trig_tables.h"

static inline s32 ringMinimum(s32 value, s32 minimum) {
    s32 difference = (s32)((u32)minimum - (u32)value);
    return (s32)((u32)minimum - (u32)(difference & (difference >> 31)));
}

static inline s32 lookupCos(s32 angle) {
    s32 sign = angle >> 31;
    s32 absAngle = (angle ^ sign) - sign;
    return rcossin_tbl[absAngle].part.cosine;
}

static inline s32 lookupSin(s32 angle) {
    return angle >= 0 ? -rcossin_tbl[angle].part.sine : rcossin_tbl[-angle].part.sine;
}

s32 initializeMovingRing(MovingAreaEffect *ring, void *arguments) {
    EffectPosition *origin;
    s32 *color;
    EffectPosition *velocity;
    Matrix *transform;
    s32 packed, blue, green, red, i;

    origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    color = NEXT_SPAWN_ARG(arguments, s32 *);
    ring->height = ringMinimum((s16)NEXT_SPAWN_ARG(arguments, s32), 8);
    ring->radiusScale = ringMinimum((s16)NEXT_SPAWN_ARG(arguments, s32), 0);
    ring->earlyGrowth = ringMinimum((s16)NEXT_SPAWN_ARG(arguments, s32), 32);
    ring->duration = ringMinimum(NEXT_SPAWN_ARG(arguments, s32), 1);
    ring->owner = NEXT_SPAWN_ARG(arguments, struct Entity *);
    velocity = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    if (velocity) {
        ring->velocity = *velocity;
        ring->moving = 1;
    } else {
        ring->velocity.z = 0;
        ring->velocity.y = 0;
        ring->velocity.x = 0;
        ring->moving = 0;
    }

    transform = NEXT_SPAWN_ARG(arguments, Matrix *);
    ring->texture = NEXT_SPAWN_ARG(arguments, const QuadTexture *);
    ring->hitMode = NEXT_SPAWN_ARG(arguments, s32);
    ring->radialImpulse = NEXT_SPAWN_ARG(arguments, s32);
    ring->liftImpulse = NEXT_SPAWN_ARG(arguments, s32);
    ring->affectsOwner = NEXT_SPAWN_ARG(arguments, s32);
    ring->damage = (s32)((u32)ring->radialImpulse + (u32)ring->liftImpulse) / 4;
    if (!transform) {
        SET_IDENTITY_ROTATION(&ring->matrix);
    } else {
        ring->matrix.transform = *transform;
    }
    ring->matrix.transform.t[0] = origin->x;
    ring->matrix.transform.t[1] = origin->y;
    ring->matrix.transform.t[2] = origin->z;
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(ring)->position, origin->x, origin->y, origin->z);
    entityHeaderFromPayload(ring)->collisionRadius = 1;
    ring->age = 0;
    ring->extent = 0;
    {
        s32 minLate = 16;
        ring->lateGrowth = ringMinimum(ring->earlyGrowth / 4, minLate);
    }

    packed = *color;
    red = packed & 255;
    green = (packed >> 8) & 255;
    blue = (packed >> 16) & 255;
    green /= ring->duration;
    blue /= ring->duration;
    red /= ring->duration;
    ring->colorStep = ((blue & 255) << 16) | ((green & 255) << 8) | (red & 255);

    for (i = 0; i < 32; i++) {
        s32 angle = i * 128;
        RingPoint *pt = &ring->points[i];
        pt->x = lookupCos(angle);
        pt->z = lookupSin(angle);
    }
    for (i = 15; i >= 0; i--)
        ring->playerHit[i] = 0;

    ring->soundIndex = 26;
    ring->pitch = 1200;
    spawnEntity(ENTITY_TRACKED_SOUND, ring->soundIndex,
                SOUND_WITH_POSITION | SOUND_WITH_PITCH | SOUND_VARY_PITCH, origin->x, origin->y, origin->z, ring->pitch);
    ring->color = *color;
    return spawnCollisionCorners(&ring->corners, origin, (struct Entity *)ring);
}
