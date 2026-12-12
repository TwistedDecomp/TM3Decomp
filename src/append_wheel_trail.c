#include "vehicle_health.h"
#include "map_quad.h"

void appendWheelTrail(VehicleVitals *vehicle, MapQuad *quad) {
    if (!vehicle->trailHead)
        vehicle->trailHead = quad;
    else
        vehicle->trailTail->next = quad;
    vehicle->trailTail = quad;
    quad->next = 0;
    vehicle->trailCount++;
}
