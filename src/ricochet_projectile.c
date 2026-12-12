#include "gte_vector.h"
#include "cheat_codes.h"
#include "map_collision.h"
#include "scaled_position.h"
#include "gte_rotation.h"
#include "gte_long_vector.h"
#include "vehicle_collision.h"
#include "vehicle_projectile.h"
#include "entity_storage.h"

extern const char ricochetKillFormat[];
extern const TransformVector ricochetImpactScale[];
extern s32 isEntityOutsideMapTiles(struct Entity *entity);

static inline s32 roundQ12(u32 value) {
    return (s32)(value + 0x800u) >> 12;
}

#define SET_POINT(out, X, Y, Z) { \
    __typeof__(out) dest = (out); \
    s32 x = (X), y = (Y), z = (Z); \
    dest->x = x; \
    dest->y = y; \
    dest->z = z; \
}

static inline void advanceRicochet(VehicleContact *shot, TransformVector *movement) {
    MapVertex *end = &shot->end;

    SET_POINT(&shot->start, end->x, end->y, end->z);
    gteAddScaledVec16To16Q12(&end->x, 0x88, &shot->velocity.x, &end->x);
    POSITION_DELTA(movement, end, &shot->start);
}

/* The reflection uses a normalized short direction and a full-width motion vector. */
typedef struct {
    MapVertex direction;
    TransformVector vector;
} RicochetTrace;

void updateRicochetProjectile(VehicleEffect *projectile) {
    VehicleContact *shot = (VehicleContact *)projectile;
    MapCollisionHit hit;
    RicochetTrace trace;
    TransformVector impact;
    TransformVector scale;
    TransformVector *motion;
    MapVertex *end, *velocity;
    TransformVector *impactPoint;
    s32 speed, speedLimit, dot, collisions;

    if (shot->hitVehicle) {
        s32 *point = shot->hitPosition;
        SET_POINT(&shot->end, point[0], point[1], point[2]);
        shot->terrainMaterial = 0;
        if (entityHeaderFromPayload(shot->hitVehicle)->kind == 0)
            applyVehicleDamage(shot->hitVehicle, (u8 *)shot->ignoredVehicle, shot->damage,
                               point, ricochetKillFormat, shot->sourceName, shot->weaponName);
        resolveProjectileImpact((struct Entity *)shot);
        return;
    }

    motion = &trace.vector;
    advanceRicochet(shot, motion);
    collisions = 0;
    end = &shot->end;
    velocity = &shot->velocity;
    gteVecLength(&trace.vector.x);
    SET_POINT(&trace.vector, velocity->x, velocity->y, velocity->z);
    speedLimit = shot->speedLimit;
    speed = gteVecLength(&trace.vector.x);
    {
        s32 minimumSpeed = 1024;
        s32 difference = (u32)minimumSpeed - speed;
        /* Clamp the speed to the projectile limit after applying the 1024-unit floor. */
        minimumSpeed -= (u32)(difference & (difference >> 31));
        speedLimit -= (u32)minimumSpeed;
        speedLimit &= speedLimit >> 31;
        speed = (u32)speedLimit + minimumSpeed;
    }

    impactPoint = &impact;
    while (traceMapSegment(&shot->start, end, 2, &hit) == 1) {
        s32 *point = hit.position;
        s32 rawX = point[0], rawY = point[1], rawZ = point[2];
        impact.x = rawX;
        impactPoint->y = rawY;
        impactPoint->z = rawZ;
        {
            s32 newX = roundQ12(rawX), newY = roundQ12(impact.y), newZ = roundQ12(impact.z);
            shot->end.x = newX;
            end->y = newY;
            end->z = newZ;
        }
        if (++collisions >= 4 || hit.material == 7) {
            shot->terrainMaterial = 0;
            resolveProjectileImpact((struct Entity *)shot);
            return;
        }
    }
    if (collisions) {
        trace.direction.x = shot->start.x - roundQ12(hit.position[0]);
        trace.direction.y = shot->start.y - roundQ12(hit.position[1]);
        trace.direction.z = shot->start.z - roundQ12(hit.position[2]);
        gteNormalizeVec16To16(&trace.direction.x, &trace.direction.x);
        dot = 2 * roundQ12((u32)hit.normal[0] * trace.direction.x +
                           (u32)hit.normal[1] * trace.direction.y +
                           (u32)hit.normal[2] * trace.direction.z);
        trace.vector.x = roundQ12((u32)hit.normal[0] * dot) - trace.direction.x;
        trace.vector.y = roundQ12((u32)hit.normal[1] * dot) - trace.direction.y;
        trace.vector.z = roundQ12((u32)hit.normal[2] * dot) - trace.direction.z;
        {
            TransformVector *reflected = &trace.vector;
            gteNormalizeVec32To16(&reflected->x, &trace.direction.x);
            gteScaleVec16To32Q12(&reflected->x, speed, &trace.direction.x);
            SET_POINT(&shot->velocity, reflected->x, reflected->y, reflected->z);
        }
    }
    shot->velocity.y += 512;
    shot->transform.t[0] = (shot->start.x + shot->end.x) / 2;
    shot->transform.t[1] = (shot->start.y + shot->end.y) / 2 - 64;
    shot->transform.t[2] = (shot->start.z + shot->end.z) / 2;
    {
        s16 *position = entityHeaderFromPayload(shot)->position;
        s32 x = shot->transform.t[0], y = shot->transform.t[1], z = shot->transform.t[2];
        position[0] = x;
        position[1] = y;
        position[2] = z;
    }
    RotMatrixX(((u32)((speed - 1024) / 1024) << 6) | 32, &shot->transform);
    orthonormalizeFromForwardAxis(&shot->transform);
    if (isCheatEnabled(CHEAT_DOUBLE_PROJECTILE_RADIUS)) {
        scale = ricochetImpactScale[0];
        ScaleMatrix(&shot->transform, &scale);
    }
    shot->age++;
    if (isEntityOutsideMapTiles((struct Entity *)shot)) {
        shot->terrainMaterial = 0;
        resolveProjectileImpact((struct Entity *)shot);
    }
}
