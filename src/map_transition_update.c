#include "gte_vector.h"
#include "psyq_matrix.h"
#include "entity_spawn.h"
#include "map_transition.h"
#include "gte_sqrt.h"
#include "gte_square.h"
#include "map_primitive.h"
#include "pivot_rotation.h"

/* Small-data pointer to the primitive table; tile_map.c holds its definition. */
GouraudMapPrimitive *mapGouraudPrimitives;

extern GteVector *SquareSL0(MapVertex *input, GteVector *squares);

#include "impact_positions.h"

static inline void storePosition(MapVertex *out, s32 x, s32 y, s32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void readForward(GteVector *direction, const Matrix *basis) {
    s32 x = basis->m[2], y = basis->m[5], z = basis->m[8];
    direction->component[0] = x;
    direction->component[1] = y;
    direction->component[2] = z;
}

static inline s32 roundedQ12(s32 value) {
    return (s32)((u32)value + 0x800) >> 12;
}

static inline s32 vectorLengthFromSquares(const GteVector *squares) {
    u32 sum = (u32)squares->component[0] + squares->component[1] + squares->component[2];
    return SquareRoot0((s32)sum);
}

/* The smaller of two values, without a branch. Retail holds the limit in a
 * register for both the subtraction and the final addition. */
static inline s32 smaller(s32 value, s32 limit) {
    s32 excess = value - limit;
    return (excess & (excess >> 31)) + limit;
}

extern int abs(int);

/* Move toward the target by at most `limit` along one axis. */
static inline s32 stepComponent(s16 delta, s32 limit) {
    s32 distance = delta;
    s32 sign = (distance > 0) - (distance < 0);
    return sign * smaller(abs(distance), limit);
}

/*
 * Per-frame update of a map piece moving to its next frame.
 *
 * After the frame's start delay the piece turns its forward axis toward the
 * target's (about their cross product, until the two are nearly parallel) and
 * slides toward the target position with a speed limit that grows each frame.
 * When both motions have finished, the map entry is released and the entity
 * removed. Every `emissionInterval` frames one of the frame's primitives
 * spawns an effect at its first vertex.
 */
void updateMapTransition(MapTransition *transition) {
    Matrix *current = &transition->current.transform;
    Matrix *target = &transition->target;
    MapVertex position;
    TransformAxis axis;
    GteVector forward, targetForward, cross;
    MapVertex delta, destination;
    s32 limit;
    MapVertex *saved;

    transition->age++;
    saved = &position;
    copyPosition((EffectPosition *)saved, (struct Entity *)transition);
    if (transition->age > transition->entry->frames[transition->state].startDelay) {
        if (transition->motion.fields.rotating) {
            GteVector *from = &forward, *to = &targetForward, *normal = &cross;

            /* Cross product of the two forward axes, rounded out of Q12, then
               its squared components. */
            readForward(from, current);
            readForward(to, target);
            OuterProduct0(from, to, normal);
            cross.component[0] = roundedQ12(cross.component[0]);
            cross.component[1] = roundedQ12(cross.component[1]);
            cross.component[2] = roundedQ12(cross.component[2]);
            Square0(normal, from);
            if (vectorLengthFromSquares(&forward) > 512) {
                /* Turn about the cross product without moving, then advance
                   the angle and accelerate the turn up to its limit. */
                gteNormalizeVec32To16(normal->component, &axis.x);
                storePosition(saved, current->t[0], current->t[1], current->t[2]);
                buildAxisAngleRotation(&axis.x, transition->motion.fields.angle, current);
                current->t[0] = position.x;
                current->t[1] = position.y;
                current->t[2] = position.z;
                transition->motion.fields.angle += ((u32)transition->angularSpeed + 0x800) >> 12;
                transition->angularSpeed = smaller(transition->angularSpeed + 0x400, 0x80000);
            } else {
                transition->motion.fields.rotating = 0;
            }
        }
        if (transition->motion.fields.translating) {
            MapVertex *step = &delta;
            MapVertex *end = &destination;
            s32 dx, dy, dz;
            storePosition(end, target->t[0], target->t[1], target->t[2]);
            POSITION_DELTA(step, end, &position);
            limit = (transition->speed + 0x800) >> 12;
            dx = stepComponent(delta.x, limit);
            dy = stepComponent(delta.y, limit);
            dz = stepComponent(delta.z, limit);
            position.x += dx;
            position.y += dy;
            position.z += dz;
            transition->current.transform.t[0] = position.x;
            transition->current.transform.t[1] = position.y;
            transition->current.transform.t[2] = position.z;
            setEffectPosition((EffectPosition *)entityHeaderFromPayload(transition)->position, position.x, position.y,
                              position.z);
            transition->speed += 0x800;
            if (transition->speed > 0x44444)
                transition->speed = 0x44444;
            /* Retail tests the distance before this frame's movement. */
            SquareSL0(step, &forward);
            if (vectorLengthFromSquares(&forward) < 32)
                transition->motion.fields.translating = 0;
        }
        if ((transition->motion.word & 0xffff0000) == 0) {
            transition->entry->transitionPending = 0;
            setMapFramePacketsEnabled(transition->entry, transition->entry->state, 1);
            requestEntityRemoval(transition);
        }
    }
    if (transition->age % transition->emissionInterval == 0) {
        GouraudMapPrimitive *emitted = mapGouraudPrimitives;
        u32 primitive;
        emitted += transition->entry->frames[transition->state].firstPrimitive;
        primitive = transition->primitive;
        /* The emission cursor includes primitiveCount before wrapping to zero. */
        emitted += primitive;
        if (primitive >= transition->entry->frames[transition->state].primitiveCount)
            transition->primitive = 0;
        else
            transition->primitive = primitive + 1;
        ApplyMatrixSV(&transition->current.transform, emitted->vertices, &delta);
        delta.x += position.x;
        delta.y += position.y;
        delta.z += position.z;
        spawnBurstParticle(&delta, 0, 800, 0, 0, BURST_DEFAULT_VOLUME);
    }
}
