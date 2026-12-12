#include "scaled_position.h"
#include "contact_points.h"
#include "vehicle_health.h"
#include "traveling_quad.h"

s32 applyTravelingQuadContact(VehicleVitals *vehicle, TravelingQuad *quad) {
    s32 scale;
    s16 rotation[3];
    s32 result[4];
    s16 *components;
    s32 *out;
    s32 x, y, z;
    if (quad->owner == (u8 *)vehicle) {
        return 0;
    }
    scale = (quad->impactStrength + 2048) >> 12;
    applyVehicleDamage(vehicle, quad->owner, scale, 0, 0);
    out = result;
    components = rotation;
    x = quad->matrix.m[2];
    y = quad->matrix.m[5];
    z = quad->matrix.m[8];
    rotation[0] = x;
    components[1] = y;
    components[2] = z;
    gteScaleVec16To32(out, scale * 8, components);
    applyContactImpulse((u8 *)vehicle, out);
    return 1;
}
