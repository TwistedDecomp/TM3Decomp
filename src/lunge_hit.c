#include "heap_block.h"
#include "vehicle_lunge.h"

extern const char lungeKillFormat[];
extern const char *vehicleRosterNames[];

static inline void setLungeVector(ModelVertex *out, s32 x, s32 y, s32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

/* How far a vehicle moved since the previous frame, as 16-bit components. */
static inline void frameDisplacement(ModelVertex *out, const VehicleVitals *vehicle) {
    const s32 *now = vehicle->transform.t;
    s32 x = now[0], y = now[1], z = now[2];
    const s32 *old = vehicle->previousPosition;
    s32 oldX = old[0], oldY = old[1], oldZ = old[2];

    x = (u32)x - oldX;
    y = (u32)y - oldY;
    z = (u32)z - oldZ;
    setLungeVector(out, x, y, z);
}

#define ALONG(axis, vector) ((axis).x * (vector).x + (axis).y * (vector).y + (axis).z * (vector).z)

/*
 * Let a lunging vehicle damage a target it is closing on. The attacker must
 * still be lunging, be moving along its facing (or backwards when reversing),
 * and still be moving that way relative to the target. Each target is hit once
 * per lunge. The hit list belongs to the attacker. Returning zero lets the
 * pair solver write both vehicles' corner impulses even after a damaging hit.
 */
s32 applyLungeHit(VehicleVitals *target, LungingVehicle *attacker) {
    ModelVertex forward, motion, targetMotion;
    ModelVertex *relative, *other;
    LungeHit *hit;
    s32 fx, fy, fz;
    s32 x, y, z;

    if (attacker->ticksRemaining <= 0)
        return 0;

    fx = attacker->vehicle.transform.m[2];
    fy = attacker->vehicle.transform.m[5];
    fz = attacker->vehicle.transform.m[8];
    setLungeVector(&forward, fx, fy, fz);
    if (attacker->reverse == 1)
        setLungeVector(&forward, -fx, -fy, -fz);
    relative = &motion;
    frameDisplacement(relative, &attacker->vehicle);
    if (ALONG(forward, motion) <= 0)
        return 0;
    /* Subtract the target's own movement and test again. */
    x = relative->x;
    y = relative->y;
    z = relative->z;
    other = &targetMotion;
    frameDisplacement(other, target);
    x -= other->x;
    y -= other->y;
    z -= other->z;
    setLungeVector(relative, x, y, z);
    if (ALONG(forward, motion) <= 0)
        return 0;

    for (hit = attacker->hits; hit; hit = hit->next) {
        if (hit->vehicle == target)
            return 0;
    }
    hit = allocateHeapBlock(sizeof(*hit));
    if (hit) {
        hit->vehicle = target;
        hit->next = attacker->hits;
        attacker->hits = hit;
        applyVehicleDamage(target, (u8 *)attacker, 600, 0, lungeKillFormat,
                           vehicleRosterNames[attacker->vehicle.character]);
    }
    return 0;
}
