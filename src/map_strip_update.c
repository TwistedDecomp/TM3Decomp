#include "gte_vector.h"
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
extern u8 overlayTintRGB[3];
/* Declared without a size: retail forms this address in two registers. */
extern EffectOffset mapStripEffectOffset[];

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
void updateMapStrip(struct Entity *entity) {
    StripEffect *strip = (StripEffect *)entity;
    EffectPosition *end = &strip->end;
    EffectPosition *previous = &strip->previous;
    MapCollisionHit hit;
    EffectPosition midpoint, impact;
    TransformVector delta, *vector;
    EffectOffset offset;
    EffectPosition *contact;
    u32 color;

    overlayTintRGB[0] = fadeChannel(overlayTintRGB[0]);
    overlayTintRGB[1] = fadeChannel(overlayTintRGB[1]);
    overlayTintRGB[2] = fadeChannel(overlayTintRGB[2]);
    setEffectPosition(previous, end->x, end->y, end->z);
    gteAddScaledVec16To16Q12(&end->x, 0x88, &strip->velocity.x, &end->x);
    midpoint.x = (strip->previous.x + strip->end.x) / 2;
    midpoint.y = (strip->previous.y + strip->end.y) / 2;
    midpoint.z = (strip->previous.z + strip->end.z) / 2;
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(strip)->position,
                      midpoint.x, midpoint.y, midpoint.z);
    vector = &delta;
    subtractPositions(vector, end, previous);
    entityHeaderFromPayload(strip)->collisionRadius = gteVecLength(&vector->x) / 2;
    if (traceMapSegment(previous, end, 0, &hit) == 1) {
        color = 0x808080;
        offset = mapStripEffectOffset[0];
        if (hit.entryIndex != -1) {
            applyMapEntryDamage(strip->damage, hit.entryIndex, end);
        } else {
            s32 materialKind = mapMaterials[hit.material].surfaceKind;
            if (materialKind == 7) {
                requestEntityRemoval(strip);
                strip->stopped = 1;
                return;
            }
        }
        contact = &impact;
        setEffectPosition(contact, roundImpactCoordinate(hit.position[0]),
                          roundImpactCoordinate(hit.position[1]),
                          roundImpactCoordinate(hit.position[2]));
        spawnRadialBurst(contact, 0, 0x80, 8, 1, 0x300,
                      mapMaterials[hit.material].surfaceKind, &offset.position, -1);
        spawnEntity(ENTITY_MOVING_RING, contact, &color, 0x50, 0x555, 0x180, 0x14, 0, 0, 0,
                      (s32)terrainRenderData->sets[5].frames[0].texture, 1, strip->impactImpulse, strip->impactImpulse, 1);
    }
    if (strip->age++ > strip->lifetime)
        requestEntityRemoval(strip);
}
