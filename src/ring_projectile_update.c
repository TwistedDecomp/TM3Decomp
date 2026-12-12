#include "gte_vector.h"
#include "scaled_position.h"
#include "transform_basis.h"
#include "vehicle_effect_trail.h"

void updateRingProjectile(VehicleEffect *effect) {
    EffectPosition *current;
    EffectPosition *midpoint;
    TransformVector delta;

    if (effect->countdown) {
        tickCountdown(effect);
        return;
    }
    if (effect->hitVehicle && entityHeaderFromPayload(effect->hitVehicle)->kind == 0) {
        resolveProjectileImpact((struct Entity *)effect);
    }
    current = &effect->current;
    setEffectPosition(&effect->previous, current->x, current->y, current->z);
    gteAddScaledVec16To16Q12(&current->x, 0x88, &effect->direction.x, &current->x);
    POSITION_DELTA(&delta, current, &effect->previous);
    gteVecLength(&delta.x);
    midpoint = (EffectPosition *)entityHeaderFromPayload(effect)->position;
    setEffectPosition(midpoint,
                      (effect->previous.x + effect->current.x) / 2,
                      (effect->previous.y + effect->current.y) / 2,
                      (effect->previous.z + effect->current.z) / 2);
    effect->transform.t[0] = effect->current.x;
    effect->transform.t[1] = effect->current.y;
    effect->transform.t[2] = effect->current.z;
    finishFlightFrame(effect);
}
