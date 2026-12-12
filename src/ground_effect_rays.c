#include "ground_area_effect.h"
#include "map_collision.h"
#include "gte_trig_tables.h"

extern EffectOffset groundRayEnds[8][5];
u16 groundRayRadius, groundRayMapDamage;

/*
 * Cast the ground effect's damage rays. Eight spokes, 0x200 apart, each get
 * five end points at falling elevations on a sphere of the effect radius
 * around the owning entity. Every ray that hits a map entry damages it.
 */
void castGroundEffectRays(GroundEffect *effect) {
    EffectPosition center;
    MapCollisionHit hit;
    s32 radius = groundRayRadius;
    s32 spoke, sample, product;
    const s16 *origin = entityHeaderFromPayload(effect)->position;

    setEffectPosition(&center, origin[0], origin[1], origin[2]);
    for (spoke = 0; spoke < 8; spoke++) {
        s32 angle = spoke * 0x200;
        s32 elevation = 0x400;
        TrigSample heading;
        s32 sine, headingSine, headingCosine;

        if (angle >= 0) {
            heading = rcossin_tbl[angle];
            sine = -heading.part.sine;
        } else {
            heading = rcossin_tbl[-angle];
            sine = heading.part.sine;
        }
        headingCosine = heading.part.cosine;
        headingSine = sine;
        for (sample = 0; sample < 5; sample++) {
            s32 horizontal, sign, magnitude;

            elevation -= 0x199;
            sign = elevation >> 31;
            magnitude = (elevation ^ sign) - sign;
            product = radius * rcossin_tbl[magnitude].part.cosine;
            horizontal = (product + 0x800) >> 12;
            product = horizontal * headingCosine;
            groundRayEnds[spoke][sample].position.x = center.x + ((product + 0x800) >> 12);
            /* One statement: the destination is addressed before the sine is chosen. */
            groundRayEnds[spoke][sample].position.y =
                center.y - ((horizontal * (elevation >= 0 ? -rcossin_tbl[elevation].part.sine
                                                          : rcossin_tbl[-elevation].part.sine) +
                             0x800) >> 12);
            product = horizontal * headingSine;
            groundRayEnds[spoke][sample].position.z = center.z + ((product + 0x800) >> 12);
        }
    }

    for (spoke = 0; spoke < 8; spoke++) {
        for (sample = 0; sample < 5; sample++) {
            EffectOffset *end = &groundRayEnds[spoke][sample];
            if (traceMapSegment(&center, &end->position, 0, &hit) == 1 && hit.entryIndex != -1) {
                /* Retail passes the first point of the spoke indexed by sample. */
                applyMapEntryDamage(groundRayMapDamage, hit.entryIndex, &groundRayEnds[sample][0].position);
            }
        }
    }
}
