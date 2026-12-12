#include "gte_vector.h"
#include "psyq_matrix.h"
#include "vehicle_collision.h"
#include "gte_square.h"
#include "transform_basis.h"

extern void triggerPlayerRumble(s32 viewport, s32 value);

/* Move a world position into the vehicle's frame: subtract the translation,
 * then rotate with the transposed matrix already loaded into the GTE. */
static inline void localPoint(const MapVertex *point, const Matrix *transform,
                              MapVertex *offset, s32 *local) {
    const s32 *translation = transform->t;
    s32 x = point->x, y = point->y, z = point->z;
    s32 dx = translation[0], dy = translation[1], dz = translation[2];
    x -= dx;
    y -= dy;
    z -= dz;
    offset->x = x;
    offset->y = y;
    offset->z = z;
    gteRotateVec16To32(&offset->x, local);
}

/* The segment points are read and written as three-member structures.
 * MapSegment declares them as arrays; retail's instruction order needs member
 * accesses here, which the compiler treats as structure fields. */
static inline void segmentDelta(TransformVector *out, const TransformVector *end,
                                const TransformVector *start) {
    s32 x = end->x, y = end->y, z = end->z;
    x -= start->x;
    y -= start->y;
    z -= start->z;
    out->x = x;
    out->y = y;
    out->z = z;
}

#define insideBounds(bounds, point) \
    ((bounds).minimum.x < (point)[0] && (point)[0] < (bounds).maximum.x && \
     (bounds).minimum.z < (point)[2] && (point)[2] < (bounds).maximum.z && \
     (bounds).minimum.y < (point)[1] && (point)[1] < (bounds).maximum.y)

static inline void subtractStartFromVertex(GteVector *out, const MapVertex *start, const MapVertex *point) {
    s32 x = point->x, y = point->y, z = point->z;
    x -= start->x;
    y -= start->y;
    z -= start->z;
    out->component[0] = x;
    out->component[1] = y;
    out->component[2] = z;
}

static inline void subtractStartFrom(GteVector *out, const MapVertex *start, const s32 *position) {
    s32 x = position[0], y = position[1], z = position[2];
    x -= start->x;
    y -= start->y;
    z -= start->z;
    out->component[0] = x;
    out->component[1] = y;
    out->component[2] = z;
}

static inline void setVertex(MapVertex *out, s32 x, s32 y, s32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

/* Each use has its own pointer to the result, as retail's first store (direct)
 * and later stores (through a register) show. */
#define toQ12(out, point) \
    { \
        s32 *scaled = (out); \
        scaled[0] = (point)[0] << 12; \
        scaled[1] = (point)[1] << 12; \
        scaled[2] = (point)[2] << 12; \
    }

#define squaredLength(v) \
    ((v).component[0] * (v).component[0] + (v).component[1] * (v).component[1] + \
     (v).component[2] * (v).component[2])

/*
 * Test a contact's travel segment against a vehicle's bounding box.
 *
 * The segment is moved into the vehicle's frame and projected onto each of
 * the six bound faces in both directions. A face that neither direction
 * crosses still counts when one endpoint lies inside the box. The first
 * candidate replaces the contact's saved hit unless that saved hit is at
 * least as close to the segment start, then it is rotated back to world space.
 * Returns 1 when the vehicle becomes the contact's hit.
 */
s32 testContactAgainstVehicle(VehicleVitals *vehicle, VehicleContact *contact) {
    Matrix transpose;
    GteVector projection;
    MapVertex offset;
    MapSegment forward, reverse;
    MapVertex localHit;
    GteVector difference;
    s32 flags, face;
    MapVertex *localOffset;
    TransformVector *forwardStart, *reverseStart;
    TransformVector *forwardDelta, *reverseDelta;

    if (contact->ignoredVehicle == vehicle)
        return 0;
    TransposeMatrix(&vehicle->transform, &transpose);
    SetRotMatrix(&transpose);
    localOffset = &offset;
    reverseStart = (TransformVector *)reverse.start;
    localPoint(&contact->end, &vehicle->transform, localOffset, (s32 *)reverseStart);
    forwardStart = (TransformVector *)forward.start;
    localPoint(&contact->start, &vehicle->transform, localOffset, (s32 *)forwardStart);
    forwardDelta = (TransformVector *)forward.delta;
    segmentDelta(forwardDelta, reverseStart, forwardStart);
    reverseDelta = (TransformVector *)reverse.delta;
    segmentDelta(reverseDelta, forwardStart, reverseStart);

    for (face = 0; face < 6; face++) {
        const MapCollisionFace *polygon = &vehicle->bounds.faces[face];
        s32 *result = projection.component;
        MapVertex *hit;
        GteVector *separation;
        if (projectSegmentOntoFace(polygon, &forward, 0, result) < 0 &&
            projectSegmentOntoFace(polygon, &reverse, 0, result) < 0) {
            if (insideBounds(vehicle->bounds, forward.start)) {
                toQ12(projection.component, forward.start);
            } else if (insideBounds(vehicle->bounds, reverse.start)) {
                toQ12(projection.component, reverse.start);
            } else
                continue;
        }
        hit = &localHit;
        setVertex(hit, (projection.component[0] + 0x800) >> 12, (projection.component[1] + 0x800) >> 12,
                  (projection.component[2] + 0x800) >> 12);
        /* Retail compares the local candidate before rotating it into world space.
           The saved hit and the start are already in world space. The differences
           are stored through a pointer and squared from the vector itself. */
        if (contact->hitVehicle) {
            s32 previous, distance;
            separation = &difference;
            subtractStartFrom(separation, &contact->start, contact->hitPosition);
            previous = squaredLength(difference);
            subtractStartFromVertex(separation, &contact->start, hit);
            distance = squaredLength(difference);
            if (distance >= previous)
                return 0;
        }

        contact->hitVehicle = vehicle;
        SetRotMatrix(&vehicle->transform);
        SetTransMatrix(&vehicle->transform);
        RotTrans(&localHit, (GteVector *)contact->hitPosition, &flags);
        if (vehicle->mode == 1)
            triggerPlayerRumble(vehicle->viewport, 15);
        return 1;
    }
    return 0;
}
