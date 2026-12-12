/* Stock 4.4 draft, 201/205 words. See tools/compare_source_constructs.py. */
#include "entity_spawn.h"
#include "scaled_position.h"
#include "effect_spawn_callbacks.h"
#include "map_collision.h"
#include "map_strip.h"
#include "effect_model.h"
#include "impact_positions.h"
#include "map_effect.h"

/* Three colour bytes; as an array, their stores are ordered against the
 * position reads that follow, as in retail. */
extern u8 D_80089B48[3];
/* Declared without a size: retail forms this address in two registers. */
extern const EffectOffset mapStripEffectOffset[];
extern s32 gteVecLength(const TransformVector *vector);

static inline s32 roundImpactCoordinate(s32 coordinate) {
    return (s32)((u32)coordinate + 0x800) >> 12;
}

static inline u8 fadeChannel(u8 value) {
    /* Subtract the smaller of the channel value and the fade step. */
    s32 difference = value - 12;
    return value - (12 + (difference & (difference >> 31)));
}

/*
 * Per-frame update of a map strip effect: fade the shared colour, advance the
 * leading end, keep the entity at the midpoint with half the length as its
 * radius, and on a map hit either damage the entry or stop on material kind 7,
 * then spawn the impact burst. The strip expires after its lifetime.
 */
void updateMapStrip(StripEffect *strip) {
    EffectPosition *point = &strip->end;
    EffectPosition *previous = &strip->previous;
    MapCollisionHit hit;
    EffectPosition midpoint, impact;
    TransformVector delta, *vector;
    EffectOffset offset;
    u32 color;

    D_80089B48[0] = fadeChannel(D_80089B48[0]);
    D_80089B48[1] = fadeChannel(D_80089B48[1]);
    D_80089B48[2] = fadeChannel(D_80089B48[2]);
    setEffectPosition(previous, point->x, point->y, point->z);
    gteAddScaledVec16To16Q12(&point->x, 0x88, &strip->velocity.x, &point->x);
    midpoint.x = (strip->previous.x + strip->end.x) / 2;
    midpoint.y = (strip->previous.y + strip->end.y) / 2;
    midpoint.z = (strip->previous.z + strip->end.z) / 2;
    setEffectPosition((EffectPosition *)((EntityHeader *)strip)[-1].position,
                      midpoint.x, midpoint.y, midpoint.z);
    vector = &delta;
    subtractPositions(vector, point, previous);
    ((EntityHeader *)strip)[-1].collisionRadius = gteVecLength(vector) / 2;
    if (traceMapSegment(previous, point, 0, &hit) == 1) {
        color = 0x808080;
        offset = mapStripEffectOffset[0];
        if (hit.entryIndex != -1) {
            applyMapEntryDamage(strip->damage, hit.entryIndex, point);
            point = &impact;
        } else {
            if (mapMaterials[hit.material].surfaceKind == 7) {
                requestEntityRemoval(strip);
                strip->stopped = 1;
                return;
            }
            point = &impact;
        }

        {
            s32 x = roundImpactCoordinate(hit.position[0]);
            s32 y = roundImpactCoordinate(hit.position[1]);
            s32 z = roundImpactCoordinate(hit.position[2]);
            impact.x = x;
            point->y = y;
            point->z = z;
        }
        spawnRadialBurst(point, 0, 0x80, 8, 1, 0x300,
                      mapMaterials[hit.material].surfaceKind, &offset.position, -1);
        spawnEntity(9, point, &color, 0x50, 0x555, 0x180, 0x14, 0, 0, 0,
                      (s32)terrainRenderData->sets[5].frames[0].texture, 1, strip->impactImpulse, strip->impactImpulse, 1);
    }
    if (strip->age++ > strip->lifetime)
        requestEntityRemoval(strip);
}
