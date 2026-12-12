#include "gte_vector.h"
#include "octagonal_distance.h"
#include "battle_state.h"
#include "battle_vehicle.h"
#include "entity_storage.h"
#include "transform_basis.h"

static inline s32 alignmentScore(s32 alignment) {
    return (s32)((u32)alignment * 16 + 0x800) >> 12;
}

BattleVehicle *selectVehicleAimTarget(BattleVehicle *source, const Matrix *aim) {
    s16 position[3], sourcePosition[3];
    TransformAxis direction;
    TransformVector forward, displacement;
    s32 alignment, weighted;
    s32 bestScore = (s32)0x80000000u;
    const BattleVehicle *shooter = source;
    BattleVehicle *best = 0;
    s32 i;
    s32 rangePenalty;

    {
        const s16 *point = constEntityHeaderFromPayload(shooter)->position;
        s16 *out = sourcePosition;
        s32 x = point[0], y = point[1], z = point[2];
        sourcePosition[0] = x;
        out[1] = y;
        out[2] = z;
    }
    for (i = 0; i < gBattleState.vehicleCount; ++i) {
        BattleVehicle *candidate = gBattleState.vehicles[i];
        s32 distance, score;

        if (candidate == source) {
            continue;
        }
        if (shooter->mode == 1 && (candidate->mode == 0 ||
            (candidate->mode == 1 && !gBattleState.eliminationMode))) {
            continue;
        }

        {
            const s16 *point = constEntityHeaderFromPayload(candidate)->position;
            s16 *out = position;
            s32 x = point[0], y = point[1], z = point[2];
            position[0] = x;
            out[1] = y;
            out[2] = z;
        }
        rangePenalty = approximateDistance3D(position[0] - sourcePosition[0],
                                     position[1] - sourcePosition[1],
                                     position[2] - sourcePosition[2]);
        {
            TransformVector *axis = &forward;
            s32 x = aim->m[2], y = aim->m[5], z = aim->m[8];
            forward.x = x;
            axis->y = y;
            axis->z = z;
        }
        displacement.x = (u32)position[0] - aim->t[0];
        displacement.y = (u32)position[1] - aim->t[1];
        displacement.z = (u32)position[2] - aim->t[2];
        {
            /* Clamp the distance to at least one using the retail 32-bit subtraction. */
            u32 difference = 1u - (u32)rangePenalty;
            distance = (s32)(1u - (difference & ((s32)difference >> 31)));
        }
        rangePenalty = distance;
        gteNormalizeVec32To16(&displacement.x, &direction.x);
        /* Only horizontal alignment contributes to the score. */
        alignment = (u32)(forward.x * direction.x) + forward.z * direction.z;
        if (alignment >= 0) {
            weighted = alignmentScore(alignment);
            score = (u32)weighted - distance;
        } else {
            s32 sign;
            weighted = alignmentScore(alignment);
            weighted = (u32)weighted + rangePenalty;
            /* Rear targets rank from INT_MIN by the magnitude of this sum. */
            sign = weighted >> 31;
            score = 0x80000000u + ((u32)(weighted ^ sign) - sign);
        }
        /* Equal scores select the later vehicle in the roster. */
        if (score >= bestScore) {
            bestScore = score;
            best = candidate;
        }
    }
    return best;
}
