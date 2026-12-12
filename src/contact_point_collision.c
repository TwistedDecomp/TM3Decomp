#include "contact_points.h"
#include "vector_projection.h"
#include "map_collision.h"


static inline void roundContactPosition(ContactPoint *point, ModelVertex *position) {
    s32 x = point->fixed[0];
    s32 y = point->fixed[1];
    s32 z = point->fixed[2];
    point->transformed.x = (s32)(x + 0x800u) >> 12;
    position->y = (s32)(y + 0x800u) >> 12;
    position->z = (s32)(z + 0x800u) >> 12;
}

void resolveContactPointCollision(ContactPoint *point) {
    MapCollisionHit hit;
    s32 hadContact = 0;
    s32 contacts = hadContact;
    ModelVertex *position = &point->transformed;
    s32 *fixed = point->fixed;

    while (traceMapSegment(&point->previousPosition, position, 1, &hit) == 1) {
        hadContact = 1;
        if (++contacts >= 4) {
            s32 *reset = point->fixed;
            s32 *stopped = point->velocity;
            s32 px = point->previousPosition.x;
            s32 py = point->previousPosition.y;
            s32 pz = point->previousPosition.z;
            point->fixed[0] = px * 4096;
            reset[1] = py * 4096;
            reset[2] = pz * 4096;
            roundContactPosition(point, position);
            point->velocity[0] = 0;
            stopped[1] = 0;
            stopped[2] = 0;
            return;
        }
        {
            s32 *impact = hit.position;
            s32 x = hit.position[0];
            s32 y = impact[1];
            s32 z = impact[2];
            point->fixed[0] = x;
            fixed[1] = y;
            fixed[2] = z;
        }
        roundContactPosition(point, position);
        {
            s32 *velocity = point->velocity;
            addScaledVec16To32(velocity, hit.normal, 0u - dotVec32By16(velocity, hit.normal), 12);
        }
    }

    if (hadContact) {
        s16 *direction = point->direction;
        point->hasContact = 1;
        {
            const s16 *normal = hit.normal;
            s32 x = hit.normal[0], y = (u16)normal[1], z = normal[2];
            point->direction[0] = x;
            direction[1] = y;
            direction[2] = z;
        }
        point->surface = (u8)hit.material;
    } else {
        s16 *direction = point->direction;
        point->hasContact = 0;
        point->direction[0] = 0;
        direction[1] = 0;
        direction[2] = 0;
    }
}
