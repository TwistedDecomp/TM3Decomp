#include "game_random.h"
#include "gte_vector.h"
#include "entity_spawn.h"
#include "octagonal_distance.h"
#include "battle_state.h"
#include "battle_vehicle.h"
#include "vehicle_weapons.h"
#include "impact_positions.h"
#include "grid_entity.h"
#include "gte_rotation.h"

static inline void positionDifference(EffectPosition *out, const EffectPosition *first,
                                      const EffectPosition *second) {
    s32 x = first->x, y = first->y, z = first->z;
    s32 otherX = second->x, otherY = second->y, otherZ = second->z;

    x -= otherX;
    y -= otherY;
    z -= otherZ;
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline s32 scaledSpeed(s32 direction, s32 speed) {
    return (direction * speed + 0x800) >> 12;
}

/*
 * Per-frame update of a grid entity.
 *
 * Mode 1 aims the grid: when some vehicle carries the radar weapon, the grid
 * turns its forward axis toward the nearest other vehicle. Mode 2 drifts: the
 * grid turns back toward its start when it strays past its movement radius or
 * height band, picks a random heading every 120 frames, and moves at a
 * randomised speed. Every mode but 1 then applies the configured rotation
 * steps. A grid with no hit points left is removed.
 *
 * The two scratch positions change roles: when aiming, A is the direction and
 * B the target position; when drifting, A is the grid position and B the
 * direction.
 */
void updateGridEntity(GridEntity *grid) {
    EffectPosition scratchA, scratchB;
    TransformVector delta;

    if (!grid->hitPoints) {
        requestEntityRemoval(grid);
        return;
    }
    if (grid->config->mode == 1) {
        BattleVehicle *radarCarrier = 0, *nearest = 0;
        BattleVehicle *vehicle;
        s32 bestDistance = 0x7FFFFFFF;
        s32 i;

        for (i = 0; i < gBattleState.vehicleCount; i++) {
            vehicle = gBattleState.vehicles[i];
            if (((VehicleArsenal *)vehicle)->slots[WEAPON_SLOT_RADAR].ammo) {
                radarCarrier = vehicle;
                break;
            }
        }
        if (radarCarrier) {
            for (i = 0; i < gBattleState.vehicleCount; i++) {
                vehicle = gBattleState.vehicles[i];
                if (vehicle != radarCarrier) {
                    EffectPosition *to = &scratchB;
                    s32 distance;
                    copyPosition(to, (struct Entity *)vehicle);
                    distance = approximateDistance3D(scratchB.x - grid->config->position.x,
                                             scratchB.y - grid->config->position.y,
                                             scratchB.z - grid->config->position.z);
                    if (distance < bestDistance) {
                        bestDistance = distance;
                        nearest = vehicle;
                    }
                }
            }
            if (nearest) {
                EffectPosition *direction;
                EffectPosition *to = &scratchB;
                copyPosition(to, (struct Entity *)nearest);
                direction = &scratchA;
                positionDifference(direction, to, &grid->config->position);
                gteNormalizeVec16To16(&direction->x, &direction->x);
                grid->matrix.transform.m[2] = scratchA.x;
                grid->matrix.transform.m[5] = scratchA.y;
                grid->matrix.transform.m[8] = scratchA.z;
                grid->matrix.transform.m[0] = scratchA.z;
                grid->matrix.transform.m[3] = 0;
                grid->matrix.transform.m[6] = -scratchA.x;
                orthonormalizeRotationColumns(&grid->matrix.transform, 2, 0);
            }
        }
    } else if (grid->config->mode == 2) {
        s32 changeDirection = 0;
        EffectPosition *position = &scratchA;
        TransformVector *offset;
        EffectPosition *direction;

        copyPosition(position, (struct Entity *)grid);
        offset = &delta;
        subtractPositions(offset, position, &grid->initialPosition);
        if (gteVecLength(&offset->x) / 2 >= grid->config->movementRadius ||
            grid->matrix.transform.t[1] <= grid->lowerHeight ||
            grid->matrix.transform.t[1] > grid->initialPosition.y) {
            POSITION_DELTA(&scratchB, &grid->initialPosition, &scratchA);
            changeDirection = 1;
        } else if (grid->age % 120 == 0) {
            randomizeGridDirection(&scratchB);
            changeDirection = 1;
        }
        if (changeDirection) {
            s32 random, speed;
            direction = &scratchB;
            gteNormalizeVec16To16(&direction->x, &direction->x);
            if (!scratchB.x && !scratchB.y && !scratchB.z) {
                randomizeGridDirection(direction);
                gteNormalizeVec16To16(&direction->x, &direction->x);
            }
            random = nextGameRandom();
            speed = grid->config->speed;
            speed += speed / 2 - random % speed;
            grid->velocity.x = scaledSpeed(scratchB.x, speed);
            grid->velocity.y = scaledSpeed(scratchB.y, speed);
            grid->velocity.z = scaledSpeed(scratchB.z, speed);
        }
        grid->matrix.transform.t[0] += grid->velocity.x;
        grid->matrix.transform.t[1] += grid->velocity.y;
        grid->matrix.transform.t[2] += grid->velocity.z;
        setEffectPosition((EffectPosition *)entityHeaderFromPayload(grid)->position, grid->matrix.transform.t[0],
                          grid->matrix.transform.t[1], grid->matrix.transform.t[2]);
    }

    if (grid->config->mode != 1) {
        if (grid->config->rotationStep.x) RotMatrixX(grid->config->rotationStep.x, &grid->matrix.transform);
        if (grid->config->rotationStep.y) RotMatrixY(grid->config->rotationStep.y, &grid->matrix.transform);
        if (grid->config->rotationStep.z) RotMatrixZ(grid->config->rotationStep.z, &grid->matrix.transform);
    }
    grid->age++;
    orthonormalizeFromForwardAxis(&grid->matrix.transform);
}
