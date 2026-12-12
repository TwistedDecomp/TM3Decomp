#include "effect_position.h"
#include "gte_vector.h"
#include "game_random.h"
#include "vehicle_effect_trail.h"
#include "battle_vehicle.h"
#include "owner_effect_transform.h"
#include "impact_positions.h"

static inline s32 roundQ12(u32 value) {
    return (s32)(value + 0x800) >> 12;
}

static inline s32 positivePart(s32 value) {
    s32 negative = -value;
    return -(negative & (negative >> 31));
}

void updateHomingProjectile(VehicleEffect *effect) {
    struct BattleVehicle *target;
    s32 turnLimit;

    if (effect->countdown) {
        tickCountdown(effect);
        return;
    }
    if (!advanceVehicleEffect(effect)) {
        resolveProjectileImpact((struct Entity *)effect);
        return;
    }
    target = effect->trackingTarget;
    turnLimit = effect->turnLimit;
    if (target && !isBattleVehicleRegistered(target))
        target = 0;
    if (turnLimit && target) {
        EffectPosition targetPoint;
        EffectPosition heading, desired, *unit;
        s32 delta[3], correction[3], velocity[3], strength;
        EffectPosition *point = &targetPoint;
        s32 *toward = delta, *adjustment, *motion;
        s32 *position = effect->transform.t;
        s32 x, y, z, px, py, pz;

        copyPosition(point, (struct Entity *)target);
        x = point->x;
        y = point->y;
        z = point->z;
        px = position[0];
        py = position[1];
        pz = position[2];
        x = (u32)x - px;
        y = (u32)y - py;
        z = (u32)z - pz;
        delta[0] = x;
        toward[1] = y;
        toward[2] = z;
        gteNormalizeVec16To16(&effect->direction.x, &heading.x);
        gteNormalizeVec32To16(toward, &desired.x);
        if (effect->initialSpread) {
            s32 elapsed = (s32)(effect->age * 2 - effect->initialSpread);
            s32 spread = 0u - (elapsed & (elapsed >> 31));
            if (spread) {
                s32 angle = (s32)((u32)spread + nextGameRandom() % spread);
                if (angle & 1)
                    angle = 0u - angle;
                rotateDirectionXZ(&desired, angle);
            }
        }
        if (!effect->fullTurnStrength) {
            strength = roundQ12((u32)heading.x * desired.x + (u32)heading.y * desired.y +
                                (u32)heading.z * desired.z);
            strength = positivePart(strength);
        } else {
            strength = 4096;
        }
        unit = &heading;
        adjustment = correction;
        gteScaleVec16To32Q12(adjustment, roundQ12((u32)strength * turnLimit), &desired.x);
        addSteering(unit, adjustment);
        gteNormalizeVec16To16(&unit->x, &unit->x);
        motion = velocity;
        gteScaleVec16To32Q12(motion, effect->speed, &unit->x);
        setEffectPosition(&effect->direction, motion[0], motion[1], motion[2]);
        updateEffectFacing(effect, motion);
    }
    finishFlightFrame(effect);
}
