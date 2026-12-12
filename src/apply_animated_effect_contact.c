#include "vehicle_health.h"
#include "animated_effect.h"
#include "effect_spawn_callbacks.h"

s32 applyAnimatedEffectContact(u8 *owner, AnimatedEffect *effect) {
    if (effect->owner == (struct Entity *)owner) {
        return 0;
    }
    refreshVehicleEffect(owner, 0);
    applyVehicleDamage((VehicleVitals *)owner, 0, effect->contactDamage, 0, 0);
    return 1;
}
