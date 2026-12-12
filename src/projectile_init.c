#include "gte_vector.h"
#include "psyq_matrix.h"
#include "scaled_position.h"
#include "tracked_sound.h"
#include "cheat_codes.h"
#include "projectile_tuning.h"
#include "weapon_slot.h"
#include "rounded_multiply.h"
#include "entity_spawn_args.h"
#include "vehicle_projectile.h"
#include "bullet_flight.h"
#include "transform_basis.h"

extern char weaponSpecialLabel[];

#define SET_AXIS(dest, vx, vy, vz) { \
    TransformAxis *out = (dest); \
    s32 x = (vx), y = (vy), z = (vz); \
    (dest)->x = x; \
    out->y = y; \
    out->z = z; \
}

#define SET_S16(dest, vx, vy, vz) { \
    s16 *out = (dest); \
    s32 x = (vx), y = (vy), z = (vz); \
    (dest)[0] = x; \
    out[1] = y; \
    out[2] = z; \
}

#define COPY_AXIS(dest, src) { \
    const TransformAxis *in = (src); \
    TransformAxis *out = (dest); \
    s32 x = (src)->x, y = (s16)in->y, z = (s16)in->z; \
    (dest)->x = x; \
    out->y = y; \
    out->z = z; \
}

#define COPY_S32_TO_POS(dest, src) { \
    EffectPosition *out = (dest); \
    const s32 *in = (src); \
    s32 x = (src)[0], y = in[1], z = in[2]; \
    (dest)->x = x; \
    out->y = y; \
    out->z = z; \
}

#define ADD_AXIS(dest, left, right) { \
    TransformVector *out = (dest); \
    const TransformAxis *lhs = (left); \
    const TransformAxis *rhs = (right); \
    s32 lx = (left)->x, ly = (s16)lhs->y, lz = (s16)lhs->z; \
    s32 rx = (right)->x, ry = (s16)rhs->y, rz = (s16)rhs->z; \
    lx = (u32)lx + rx; \
    ly = (u32)ly + ry; \
    lz = (u32)lz + rz; \
    (dest)->x = lx; \
    out->y = ly; \
    out->z = lz; \
}

static inline void loadTrailSettings(VehicleEffect *effect, s32 kind) {
    effect->trailCount = projectileTrailCount[kind];
    effect->trailInterval = projectileTrailInterval[kind];
    effect->trailRadius = projectileTrailRadius[kind];
}

static inline void initializeTrail(VehicleEffect *effect, s32 kind, EffectPosition *origin) {
    s32 i;

    effect->trailMode = projectileTrailMode[kind];
    if (effect->trailMode == 1) {
        if (projectileTrailCount[kind] && (projectileTrailRed[kind] || projectileTrailGreen[kind] || projectileTrailBlue[kind])) {
            u8 r, g, b;

            loadTrailSettings(effect, kind);
            r = projectileTrailRed[kind];
            g = projectileTrailGreen[kind];
            b = projectileTrailBlue[kind];
            effect->redStep = (u32)r / effect->trailCount;
            effect->greenStep = (u32)g / effect->trailCount;
            effect->blueStep = (u32)b / effect->trailCount;
            for (i = 0; i < effect->trailCount; ++i) {
                effect->left[i].x = origin->x;
                effect->left[i].y = origin->y;
                effect->left[i].z = origin->z;
                effect->right[i].x = origin->x;
                effect->right[i].y = origin->y;
                effect->right[i].z = origin->z;
                effect->top[i].x = origin->x;
                effect->top[i].y = origin->y;
                effect->top[i].z = origin->z;
            }
            effect->trailIndex = effect->trailCount - 1;
        } else {
            effect->trailMode = 0;
        }
    } else {
        loadTrailSettings(effect, kind);
    }
}

/*
 * Initialize a spawned vehicle projectile: orient its frame from the aim
 * matrix plus spread offset, apply launch recoil to the owner, add the owner's
 * forward velocity component, configure hit radius and ribbon trail, and
 * trigger its launch sound.
 */
s32 initProjectile(VehicleEffect *effect, void *arguments) {
    s32 weaponSlot = NEXT_SPAWN_ARG(arguments, s32);
    s32 kind = NEXT_SPAWN_ARG(arguments, s32);
    VehicleVitals *owner;
    u8 *ownerArg = NEXT_SPAWN_ARG(arguments, u8 *);
    struct BattleVehicle *target = NEXT_SPAWN_ARG(arguments, struct BattleVehicle *);
    EffectPosition *origin = NEXT_SPAWN_ARG(arguments, EffectPosition *);
    Matrix *aim = NEXT_SPAWN_ARG(arguments, Matrix *);
    s32 skipRecoil = NEXT_SPAWN_ARG(arguments, s32);
    TransformAxis rotated, offset, forward;
    TransformVector sum;
    s32 velocity[3], recoil[3];
    s32 projection;

    effect->trackingTarget = target;
    effect->ownerSlot = weaponSlot;
    effect->owner = ownerArg;
    owner = (VehicleVitals *)ownerArg;
    effect->variant = kind;
    effect->definition = &projectileDefinitions[kind];

    SET_AXIS(&forward, aim->m[2], aim->m[5], aim->m[8]);
    SET_AXIS(&offset, projectileAimOffsetX[kind], projectileAimOffsetY[kind], projectileAimOffsetZ[kind]);
    ApplyMatrixSV(aim, &offset, &rotated);
    ADD_AXIS(&sum, &forward, &rotated);
    gteNormalizeVec32To16(&sum.x, &forward.x);
    effect->transform.m[2] = forward.x;
    effect->transform.m[5] = forward.y;
    effect->transform.m[8] = forward.z;
    if (forward.x && forward.z) {
        effect->transform.m[0] = forward.z;
        effect->transform.m[3] = 0;
        effect->transform.m[6] = -forward.x;
    }
    orthonormalizeRotationColumns(&effect->transform, 2, 0);

    effect->age = 0;
    effect->damage = projectileBaseDamage[kind];
    effect->turnLimit = projectileTurnLimit[kind];
    effect->duration = (projectileLifetimeQ12[kind] * 30 + 0x800) >> 12;
    effect->animationTicks = 0;
    if (isCheatEnabled(CHEAT_DOUBLE_PROJECTILE_SPEED))
        effect->speed = projectileLaunchSpeed[kind] * 2;
    else
        effect->speed = projectileLaunchSpeed[kind];
    if (isCheatEnabled(CHEAT_DOUBLE_IMPULSE))
        effect->impactImpulse = (u32)projectileImpactImpulse[kind] * 2;
    else
        effect->impactImpulse = projectileImpactImpulse[kind];
    effect->fullTurnStrength = projectileFullTurnStrength[kind];
    effect->initialSpread = projectileInitialSpread[kind];
    if (!skipRecoil) {
        SET_AXIS(&rotated, -forward.x, -forward.y, -forward.z);
        gteScaleVec16To32(recoil, projectileLaunchRecoil[kind], &rotated.x);
        applyContactImpulse((u8 *)owner, recoil);
    }
    COPY_AXIS(&rotated, &forward);
    velocity[0] = (s32)((u32)owner->contacts[7].velocity[0] + owner->contacts[6].velocity[0]) / 2;
    velocity[1] = (s32)((u32)owner->contacts[7].velocity[1] + owner->contacts[6].velocity[1]) / 2;
    velocity[2] = (s32)((u32)owner->contacts[7].velocity[2] + owner->contacts[6].velocity[2]) / 2;
    projection = dotVec32By16(velocity, &rotated.x);
    effect->speed += (s32)((u32)projection + 0x800) >> 12;
    gteScaleVec16To32Q12(velocity, effect->speed, &rotated.x);
    COPY_S32_TO_POS(&effect->direction, velocity);
    initializeBulletFlightArgs((BulletFlight *)effect, effect->owner, origin, &forward, effect->speed);

    if (isCheatEnabled(CHEAT_DOUBLE_PROJECTILE_RADIUS))
        effect->initialContactRadius = projectileContactRadius[kind] * 2;
    else
        effect->initialContactRadius = projectileContactRadius[kind];
    entityHeaderFromPayload(effect)->collisionRadius = effect->initialContactRadius;
    effect->transform.t[0] = effect->current.x;
    effect->transform.t[1] = effect->current.y;
    effect->transform.t[2] = effect->current.z;
    if (effect->ownerSlot >= 15)
        ((BulletFlight *)effect)->weaponName = weaponSpecialLabel;
    else
        ((BulletFlight *)effect)->weaponName = weaponDefinitions[effect->ownerSlot].fullName;
    initializeTrail(effect, kind, origin);
    SET_S16(entityHeaderFromPayload(effect)->position, origin->x, origin->y, origin->z);
    if ((effect->sound = effect->definition->sound) >= 0) {
        effect->soundParam = effect->definition->soundParam;
        spawnEntity(ENTITY_TRACKED_SOUND, effect->sound,
                    SOUND_WITH_OWNER | SOUND_WITH_PITCH | SOUND_WITH_VOLUME, effect, effect->soundParam, effect->definition->soundValue);
    }
    effect->field150 = projectileContactRadius[kind];
    effect->field151 = projectileContactRadius[kind];
    effect->countdown = 0;
    effect->sequence = &terrainEffectFrameSets[3];
    effect->animationFrame = 0;
    if (!projectileShadowFrontWidth[kind] || !projectileShadowRearWidth[kind] || !projectileShadowLength[kind])
        effect->drawShadow = 0;
    else
        effect->drawShadow = 1;
    return 1;
}
