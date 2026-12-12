#include "gte_vector.h"
#include "tracked_sound.h"
#include "psyq_matrix.h"
#include "game_random.h"
#include "entity_spawn.h"
#include "controller_output.h"
#include "entity_dispatch.h"
#include "effect_model.h"
#include "gte_square.h"
#include "vehicle_health.h"

static inline void setVector(GteVector *vector, s32 x, s32 y, s32 z) {
    vector->component[0] = x;
    vector->component[1] = y;
    vector->component[2] = z;
}

/*
 * Blow a vehicle apart. Every model part becomes a piece of debris thrown away
 * from the impact point, upwards, at a random speed plus the vehicle's own
 * movement. Two blasts sized from the vehicle's collision radius, a fireball
 * and a sound follow, a vehicle in mode 1 notifies its viewport (code 17),
 * and the vehicle entity is released.
 */
void explodeVehicle(VehicleVitals *vehicle, s32 *impactPosition) {
    ModelVertex center;
    GteVector velocity, position, movement;
    s32 flags;
    s32 color = 0x808080;
    s32 i, size;

    SetRotMatrix(&vehicle->transform);
    SetTransMatrix(&vehicle->transform);
    for (i = 0; i < vehicle->model.lists[0]->count; i++) {
        GteVector *transformed = &position;
        GteVector *speed = &velocity;
        GteVector *delta = &movement;
        s32 x, y, z;

        RotTrans((const TransformAxis *)&vehicle->model.lists[0]->parts[i].position, transformed, &flags);
        {
            s32 px = transformed->component[0], py = transformed->component[1], pz = transformed->component[2];
            s32 ix = impactPosition[0], iy = impactPosition[1], iz = impactPosition[2];

            px = (u32)px - ix;
            py = (u32)py - iy;
            pz = (u32)pz - iz;
            setVector(speed, px, py, pz);
        }
        if (velocity.component[1] > 0)
            velocity.component[1] = -velocity.component[1];
        velocity.component[1] <<= 2;
        gteNormalizeVec32To32(speed->component, speed->component);

        x = velocity.component[0] * (nextGameRandom() % 1024 + 512);
        y = velocity.component[1] * (nextGameRandom() % 1024 + 512);
        z = velocity.component[2] * (nextGameRandom() % 1024 + 512);
        setVector(speed, x, y, z);

        {
            const s32 *current = vehicle->transform.t, *previous = vehicle->previousPosition;
            s32 cx = current[0], cy = current[1], cz = current[2];
            s32 ox = previous[0], oy = previous[1], oz = previous[2];

            cx = (u32)cx - ox;
            cy = (u32)cy - oy;
            cz = (u32)cz - oz;
            setVector(delta, cx, cy, cz);
        }
        setVector(speed, x + ((movement.component[0] * 15) << 13),
                  y + ((movement.component[1] * 15) << 13),
                  z + ((movement.component[2] * 15) << 13));

        spawnEntity(ENTITY_MODEL_DEBRIS, transformed, speed, &vehicle->transform,
                      &vehicle->model.lists[0]->parts[i], vehicle->model.faces[0], vehicle->model.vertices[CAR_DETAIL_HIGH]);
    }

    size = (u32)entityHeaderFromPayload(vehicle)->collisionRadius << 1;
    {
        ModelVertex *point = &center;
        s32 x = impactPosition[0], y = impactPosition[1], z = impactPosition[2];
        point->x = x;
        point->y = y;
        point->z = z;
    }
    spawnBurstParticle(&center, 0, size, 0, 0, BURST_DEFAULT_VOLUME);
    spawnEntity(ENTITY_MOVING_RING, &center, &color, 80, 0x555, 128, 30, 0, 0, 0,
                  terrainRenderData->sets[5].frames[0].texture, 1, 512, 512, 1);
    /* The second blast sits half its size higher. */
    center.y -= size / 2;
    spawnBurstParticle(&center, 2, size, 0, 0, BURST_SILENT);
    spawnEntity(ENTITY_TRACKED_SOUND, 21,
                SOUND_WITH_PITCH, 1100);
    if (vehicle->mode == 1)
        triggerPlayerRumble(vehicle->viewport, 17);
    requestEntityRemoval(vehicle);
}
