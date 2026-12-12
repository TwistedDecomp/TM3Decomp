#include "vehicle_health.h"
#include "vector_projection.h"
#include "field_offset.h"

/* Each base advances by one contact stride. The offset still includes the
 * start of the array inside VehicleVitals. */
#define CONTACT_COORD(base, axis) READ_FIELD(base, VehicleVitals, contacts[0].transformed.axis)

enum { CONTACT_TIMER_LIMIT = 128 };

void updateVehicleContacts(VehicleVitals *vehicle) {
    s32 i, j;
    s32 duplicate;
    transformContactPoints(vehicle);
    resolveVehicleContactCollisions(vehicle);
    /* Compare all 28 pairs after collision resolution. Coincident points
     * trigger an impulse for every contact, including the other six. */
    duplicate = 0;
    for (i = 0; i < 7; i++) {
        for (j = i + 1; j < 8; j++) {
            u8 *a = (u8 *)vehicle + i * sizeof(ContactPoint);
            u8 *b = (u8 *)vehicle + j * sizeof(ContactPoint);
            if (CONTACT_COORD(a, x) == CONTACT_COORD(b, x) &&
                CONTACT_COORD(a, y) == CONTACT_COORD(b, y) &&
                CONTACT_COORD(a, z) == CONTACT_COORD(b, z)) {
                duplicate = 1;
            }
        }
    }
    if (duplicate) {
        for (i = 0; i < 8; i++) {
            ContactPoint *point;
            s32 scale;
            if ((u32)i < 2 || i == 3 || i == 2) {
                scale = 0x800000;
            } else {
                scale = 0x1000000;
            }
            point = &vehicle->contacts[i];
            addScaledVec16To32(point->velocity, point->direction, scale, 12);
        }
    } else {
        s16 *timer = &vehicle->contactTimer;
        *timer += 4;
        if (*timer >= CONTACT_TIMER_LIMIT) {
            *timer = CONTACT_TIMER_LIMIT;
            for (i = 0; i < 8; i++) {
                ContactPoint *point = &vehicle->contacts[i];
                s32 *velocity = point->velocity;
                s16 *direction = point->direction;
                velocity[0] = 0;
                velocity[1] = 0;
                velocity[2] = 0;
                direction[0] = 0;
                direction[1] = 0;
                direction[2] = 0;
            }
        }
    }
}
