#include "gte_vector.h"
#include "field_offset.h"
#include "vehicle_health.h"
#include "cheat_codes.h"
#include "contact_points.h"
#include "controller_output.h"
#include "weapon_impulse.h"

void applyContactImpulse(u8 *entity, s32 *delta) {
    s32 i;
    s32 rounded[3];
    s32 magnitude;
    s32 preset;
    s32 offset;

    if (isCheatEnabled(CHEAT_DOUBLE_IMPULSE) != 0) {
        delta[0] = (u32)delta[0] << 1;
        delta[1] = (u32)delta[1] << 1;
        delta[2] = (u32)delta[2] << 1;
    }

    for (i = 0, offset = FIELD_OFFSET(VehicleVitals, contacts); i < 8; offset += sizeof(ContactPoint), i++) {
        ContactPoint *point = (ContactPoint *)(entity + offset);
        s32 *impulse = point->impulse;
        s32 x, y, z;
        x = impulse[0];
        y = impulse[1];
        z = impulse[2];
        x += delta[0];
        y += delta[1];
        z += delta[2];
        impulse[0] = x;
        impulse[1] = y;
        impulse[2] = z;
    }

    rounded[0] = (delta[0] + 0x800) >> 12;
    rounded[1] = (delta[1] + 0x800) >> 12;
    rounded[2] = (delta[2] + 0x800) >> 12;
    magnitude = gteVecLength(rounded);

    preset = 1;
    for (i = 0; i < 6; i++) {
        if (magnitude < weaponImpulseThresholds[i]) {
            preset += i;
            break;
        }
    }

    if (((VehicleVitals *)entity)->mode == 1) {
        triggerPlayerRumble(((VehicleVitals *)entity)->viewport, preset);
    }
}
