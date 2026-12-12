#include "gte_vector.h"
#include "game_random.h"
#include "rounded_multiply.h"
#include "psyq_memory.h"
#include "battle_state.h"
#include "effect_position.h"
#include "entity_storage.h"
#include "gte_sqrt.h"
#include "hud_frame.h"
#include "battle_vehicle.h"
#include "vehicle_health.h"

#include "impact_positions.h"

static inline void setAxis(TransformAxis *axis, s32 x, s32 y, s32 z) {
    axis->x = x;
    axis->y = y;
    axis->z = z;
}

/* Packet setters in the SDK's style; each takes the element's address. */
#define setTileBlend(tile, blend) \
    ((blend) ? ((tile)->code = (tile)->code | 2) : ((tile)->code = (tile)->code & ~2))
#define setTileColor(tile, r, g, b) ((tile)->red = (r), (tile)->green = (g), (tile)->blue = (b))
#define setTilePosition(tile, px, py) ((tile)->x = (px), (tile)->y = (py))

#define projectOffset(axis, offset) \
    (((axis).x * (offset).x + (axis).y * (offset).y + (axis).z * (offset).z + 0x800) >> 12)

/*
 * Place the other vehicles on a player's radar.
 *
 * Each vehicle's offset from the viewer is projected onto the viewer's right
 * and forward axes, scaled, and clamped to a 22-pixel circle. The target's
 * marker is drawn solid and the others blended; vehicles in another group
 * blink, each on its own phase.
 */
void drawVehicleRadarContacts(BattleVehicle *viewer, BattleVehicle *target, PlayerHud *hud, GpuTag *head) {
    TransformAxis forward, right;
    EffectPosition origin;
    TransformVector offset;
    EffectPosition position;
    s32 group, i;
    TransformAxis *front, *side;
    EffectPosition *center;

    front = &forward;
    setAxis(front, viewer->matrix.m[2], 0, viewer->matrix.m[8]);
    gteNormalizeVec16To16(&front->x, &front->x);
    side = &right;
    setAxis(side, forward.z, 0, -forward.x);
    center = &origin;
    copyPosition(center, (struct Entity *)viewer);
    group = viewer->groupInfo->group;

    for (i = 0; i < gBattleState.vehicleCount; ++i) {
        BattleVehicle *vehicle = gBattleState.vehicles[i];
        s32 x, y, radiusSquared;

        if (vehicle == viewer) {
            continue;
        }
        if (vehicle->groupInfo->group != group) {
            u32 phase = (u32)getBattleFrameNumber() + i * (8 / gBattleState.vehicleCount);
            if ((phase >> 3) & 1) {
                continue;
            }
        }
        {
            EffectPosition *place = &position;
            TransformVector *shift = &offset;
            copyPosition(place, (struct Entity *)vehicle);
            POSITION_DELTA(shift, place, &origin);
        }
        x = projectOffset(right, offset);
        y = -projectOffset(forward, offset);
        x = multiplyShiftRounded(x, 8, 12);
        y = multiplyShiftRounded(y, 8, 12);
        radiusSquared = x * x + y * y;
        if (radiusSquared > 22 * 22) {
            s32 radius = SquareRoot0(radiusSquared);
            x = x * 22 / radius;
            y = y * 22 / radius;
        }

        setTileBlend(&hud->radarTiles[i], vehicle != target);
        setTileColor(&hud->radarTiles[i], vehicle->driveSettings->radarRed, vehicle->driveSettings->radarGreen,
                     vehicle->driveSettings->radarBlue);
        setTilePosition(&hud->radarTiles[i], x + 33, y + 48);
        gpuLinkPacket(head, &hud->radarTiles[i].tag);
    }
}
