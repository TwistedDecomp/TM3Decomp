#include "gte_vector.h"
#include "map_collision.h"
#include "scaled_position.h"
#include "bullet_flight.h"
#include "transform_basis.h"

extern const char bulletKillFormat[];

#define IMPACT_DISPLACEMENT(dest, current, previous) { \
    const s32 *first = (current); \
    const EffectPosition *second = (previous); \
    TransformVector *out = (dest); \
    s32 x = first[0]; \
    s32 y = first[1]; \
    s32 z = first[2]; \
    s32 dx = second->x; \
    s32 dy = second->y; \
    s32 dz = second->z; \
    x = (u32)x - dx; \
    y = (u32)y - dy; \
    z = (u32)z - dz; \
    out->x = x; \
    out->y = y; \
    out->z = z; \
}

static inline s32 squaredLength(const TransformVector *v) {
    return (u32)v->x * v->x + (u32)v->y * v->y + (u32)v->z * v->z;
}

static inline s32 roundPosition(u32 value) {
    return (s32)(value + 0x800) >> 12;
}

s32 advanceBulletFlight(BulletFlight *shot, struct Entity *boundsEntity, s32 terrainDamage,
                        s32 vehicleDamage) {
    EffectPosition *end;
    MapCollisionHit *hit;
    TransformVector delta, impact;

    if (shot->hitVehicle && shot->terrainHit) {
        s32 vehicleDistance, terrainDistance;

        IMPACT_DISPLACEMENT(&impact, shot->hitPosition, &shot->start);
        vehicleDistance = squaredLength(&impact);
        IMPACT_DISPLACEMENT(&impact, shot->terrain.position, &shot->start);
        terrainDistance = squaredLength(&impact);
        if (vehicleDistance >= terrainDistance)
            shot->hitVehicle = 0;
        else
            shot->terrainHit = 0;
    }
    if (shot->terrainHit) {
        if (shot->terrain.entryIndex != -1)
            applyMapEntryDamage(terrainDamage, shot->terrain.entryIndex, &shot->end);
        return 0;
    }
    if (shot->hitVehicle) {
        s32 *point = shot->hitPosition;
        setEffectPosition(&shot->end, point[0], point[1], point[2]);
        shot->terrain.material = 0;
        if (entityHeaderFromPayload(shot->hitVehicle)->kind == 0)
            applyVehicleDamage(shot->hitVehicle, (u8 *)shot->source, vehicleDamage,
                               point, bulletKillFormat, shot->sourceName.text, shot->weaponName);
        return 0;
    }

    end = &shot->end;
    setEffectPosition(&shot->start, end->x, end->y, end->z);
    gteAddScaledVec16To16Q12(&end->x, 0x88, &shot->velocity.x, &end->x);
    hit = &shot->terrain;
    if (traceMapSegment(&shot->start, end, 0, hit) == 1 && shot->stopAtTerrain) {
        s32 rawY, rawZ;

        shot->terrainHit = 1;
        end->x = roundPosition(shot->terrain.position[0]);
        rawY = shot->terrain.position[1];
        rawZ = shot->terrain.position[2];
        end->y = roundPosition(rawY);
        end->z = roundPosition(rawZ);
        {
            s32 x = end->x, y = end->y, z = end->z;
            hit->position[0] = x;
            hit->position[1] = y;
            hit->position[2] = z;
        }
    }
    POSITION_DELTA(&delta, &shot->end, &shot->start);
    entityHeaderFromPayload(boundsEntity)->collisionRadius = gteVecLength(&delta.x) / 2;
    {
        s16 *midpoint = entityHeaderFromPayload(boundsEntity)->position;
        s32 x = (shot->start.x + shot->end.x) / 2;
        s32 y = (shot->start.y + shot->end.y) / 2;
        s32 z = (shot->start.z + shot->end.z) / 2;
        midpoint[0] = x;
        midpoint[1] = y;
        midpoint[2] = z;
    }
    return 1;
}
