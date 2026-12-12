#include "vehicle_weapons.h"
#include "scaled_position.h"
#include "field_offset.h"
#include "vehicle_lunge.h"
#include "entity_dispatch.h"
#include "tracked_sound.h"
#include "entity_spawn.h"

/* Apply the same forward or reverse Q12 impulse to all eight contacts. */
void accelerateVehicleContacts(u8 *entity, s32 mode) {
    s32 i;
    s16 axis[3];
    s32 delta[3];
    s16 *direction = axis;
    s32 *acceleration;

    {
        /* Third column of the vehicle rotation matrix. */
        s32 x = READ_FIELD(entity, VehicleVitals, transform.m[2]);
        s32 y = READ_FIELD(entity, VehicleVitals, transform.m[5]);
        s32 z = READ_FIELD(entity, VehicleVitals, transform.m[8]);

        ((LungingVehicle *)entity)->reverse = mode;
        direction[0] = x;
        direction[1] = y;
        direction[2] = z;
        if (((LungingVehicle *)entity)->reverse == 1) {
            direction[0] = -x;
            direction[1] = -y;
            direction[2] = -z;
        }
    }

    acceleration = delta;
    gteScaleVec16To32(acceleration, 0x1000, axis);
    for (i = 0; i < 8; i++) {
        ContactPoint *point = &((LungingVehicle *)entity)->vehicle.contacts[i];
        s32 *current = point->acceleration;
        u32 ax = current[0];
        u32 ay = current[1];
        u32 az = current[2];

        ax += delta[0];
        ay += acceleration[1];
        az += acceleration[2];
        current[0] = ax;
        current[1] = ay;
        current[2] = az;
    }

    ((LungingVehicle *)entity)->ticksRemaining = 60;
    spawnEntity(ENTITY_TRACKED_SOUND, ((LungingVehicle *)entity)->vehicle.driveSettings->firstSoundSample,
                SOUND_WITH_OWNER, entity);
}
