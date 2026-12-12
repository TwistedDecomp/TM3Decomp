#include "gte_vector.h"
#include "psyq_matrix.h"
#include "vehicle_pair_contact.h"
#include "vehicle_box_face.h"
#include "vehicle_drill.h"
#include "gte_square.h"

s32 tryAcquireDrillTarget(VehicleVitals *other, DrillVehicle *drill) {
    VehicleVitals *vehicle = &drill->vitals;
    Matrix inverse;
    GteVector hit, local, direction;
    MapVertex center, displacement;
    MapVertex *minimum;
    MapVertex *maximum;

    if (drill->drillTicks <= 0)
        return 0;
    if (drill->drillTarget) {
        if (drill->drillTarget == other)
            return PRESERVE_TARGET_IMPULSES | PRESERVE_ATTACKER_IMPULSES;
        return 0;
    }

    maximum = &vehicle->bounds.maximum;
    minimum = &vehicle->bounds.minimum;
    {
        MapVertex *midpoint = &center;
        s32 x = maximum->x, y = maximum->y, z = maximum->z;
        s32 minX = minimum->x, minY = minimum->y, minZ = minimum->z;
        x += minX;
        y += minY;
        z += minZ;
        midpoint->x = x;
        midpoint->y = y;
        midpoint->z = z;
    }
    center.x /= 2;
    center.y /= 2;
    center.z /= 2;
    TransposeMatrix(&vehicle->transform, &inverse);

    {
        const s32 *point = other->pivot;
        s32 x = point[0], y = point[1], z = point[2];
        const s32 *base = vehicle->transform.t;
        s32 cx = base[0], cy = base[1], cz = base[2];
        MapVertex *out = &displacement;
        x = (u32)x - cx;
        y = (u32)y - cy;
        z = (u32)z - cz;
        out->x = x;
        out->y = y;
        out->z = z;
    }
    ApplyMatrix(&inverse, &displacement, &local);
    {
        const s32 *point = local.component;
        s32 x = point[0], y = point[1], z = point[2];
        const MapVertex *base = &center;
        s32 cx = base->x, cy = base->y, cz = base->z;
        GteVector *out = &direction;
        x = (u32)x - cx;
        y = (u32)y - cy;
        z = (u32)z - cz;
        out->component[0] = x;
        out->component[1] = y;
        out->component[2] = z;
    }
    gteNormalizeVec32To32(direction.component, direction.component);

    if (intersectVehicleBoxFace(&center, direction.component, minimum, maximum, hit.component) != VEHICLE_FACE_MAX_Z) {
        return 0;
    }
    drill->drillTarget = other;
    return PRESERVE_TARGET_IMPULSES | PRESERVE_ATTACKER_IMPULSES;
}
