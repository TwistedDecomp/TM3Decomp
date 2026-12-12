#include "scaled_position.h"
#include "entity_spawn.h"
#include "psyq_matrix.h"
#include "octagonal_distance.h"
#include "battle_vehicle.h"
#include "contact_points.h"
#include "pivot_rotation.h"
#include "vehicle_drill.h"
#include "tracked_sound.h"
#include "vehicle_health.h"

extern s32 rsin(s32 angle);
extern const char drillKillFormat[];
extern const char *vehicleRosterNames[];

static inline void updateDrillPitch(DrillVehicle *vehicle) {
    s32 speed = (s32)((u32)vehicle->drillSpeed * 3072 + 0x800) >> 12;
    setTrackedSoundPitch((TrackedSound *)vehicle->drillEffect, speed + 0x600);
}

void updateVehicleDrill(DrillVehicle *vehicle) {
    if (vehicle->drillTicks > 0) {
        VehicleVitals *target;
        vehicle->drillSpeed = 0x2AA;
        vehicle->vitals.controls.weaponFireRequested = 0;
        vehicle->drillTicks--;
        if (vehicle->drillTarget && isBattleVehicleRegistered(vehicle->drillTarget)) {
            target = vehicle->drillTarget;
            if (approximateDistance3D((s32)((u32)target->transform.t[0] - vehicle->vitals.transform.t[0]),
                              (s32)((u32)target->transform.t[1] - vehicle->vitals.transform.t[1]),
                              (s32)((u32)target->transform.t[2] - vehicle->vitals.transform.t[2])) > 0x400 ||
                !applyVehicleDamage(vehicle->drillTarget, (u8 *)vehicle, 15, 0,
                                    drillKillFormat, vehicleRosterNames[vehicle->vitals.character])) {
                vehicle->drillTarget = 0;
            } else {
                s32 pivot[3];
                EffectPosition drillAxis, targetAxis;
                Matrix rotation;
                Matrix *turn = &rotation;
                s32 flags;
                ModelPart *part;
                VehicleVitals *rotatedTarget;
                s32 angle = (s32)((u32)vehicle->drillAngle * 6144 + 0x800) >> 12;
                s32 wave = rsin(angle);
                s32 change = (s32)((u32)wave * 204 + 0x800) >> 12;

                {
                    s32 speed = vehicle->drillSpeed;
                    speed = (u32)speed - 204;
                    speed = (u32)speed + change;
                    vehicle->drillSpeed = speed;
                }
                part = findVehicleModelPart(&vehicle->vitals.model, CAR_DETAIL_HIGH, 4);
                SetRotMatrix(&vehicle->vitals.transform);
                SetTransMatrix(&vehicle->vitals.transform);
                RotTrans((const TransformAxis *)&part->position, (GteVector *)pivot, &flags);
                {
                    EffectPosition *out = &drillAxis;
                    s32 x = vehicle->vitals.transform.m[2];
                    s32 y = vehicle->vitals.transform.m[5];
                    s32 z = vehicle->vitals.transform.m[8];
                    drillAxis.x = x;
                    out->y = y;
                    out->z = z;
                }
                buildPivotRotation(pivot, &drillAxis.x, vehicle->drillSpeed, turn);
                rotatedTarget = vehicle->drillTarget;
                MulMatrix0(turn, &rotatedTarget->transform, &rotatedTarget->transform);
                orthonormalizeFromForwardAxis(&vehicle->drillTarget->transform);
                {
                    VehicleVitals *held = vehicle->drillTarget;
                    EffectPosition *out = &targetAxis;
                    s32 x = held->transform.m[1];
                    s32 y = held->transform.m[4];
                    s32 z = held->transform.m[7];
                    targetAxis.x = x;
                    out->y = y;
                    out->z = z;
                }
                {
                    VehicleVitals *held = vehicle->drillTarget;
                    s32 height = held->bounds.size.y;
                    s32 *origin = held->transform.t;
                    gteAddScaledVec16To32Q12(origin, height / 2, &targetAxis.x, pivot);
                }
                transformContactPoints(vehicle->drillTarget);
                resolveVehicleContactCollisions(vehicle->drillTarget);
            }
        }
        updateDrillPitch(vehicle);
    } else {
        if (vehicle->drillTarget) {
            vehicle->drillTarget = 0;
        }
        if (vehicle->drillSpeed > 0) {
            updateDrillPitch(vehicle);
            {
                s32 difference = 8u - vehicle->drillSpeed;
                vehicle->drillSpeed = 0u - (difference & (difference >> 31));
            }
        } else if (vehicle->drillEffect) {
            requestEntityRemoval(vehicle->drillEffect);
            vehicle->drillEffect = 0;
        }
    }
    vehicle->drillAngle = (vehicle->drillAngle + (u32)vehicle->drillSpeed) & 0xFFF;
}
