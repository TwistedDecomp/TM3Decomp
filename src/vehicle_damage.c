#include "cheat_codes.h"
#include "actor_update.h"
#include "battle_state.h"
#include "hud_message_queue.h"
#include "vehicle_health.h"


s32 applyVehicleDamage(VehicleVitals *target, u8 *sourceEntity, s32 damage, s32 *impactPosition,
                  const char *format, ...) {
    s32 maximum, remaining;
    char *args = (char *)(&format + 1);
    VehicleVitals *vehicle = target;
    ActorUpdate *source = (ActorUpdate *)sourceEntity;

    if (vehicle->mode == 1 && isCheatEnabled(CHEAT_IGNORE_SUBLETHAL_DAMAGE) && damage < vehicle->health)
        return 1;
    if (vehicle->health <= 0)
        return 0;

    if (gBattleState.battleMode != 2) {
        vehicle->health = (s32)((u32)vehicle->health - damage);
        if (vehicle->health <= 0 && gBattleState.playbackMode == 1 && gBattleState.battleMode == 1 &&
            (u32)vehicle->playerIndex < 2)
            vehicle->health = 1;
    }

    if (vehicle->health <= 0) {
        if (format)
            appendHudMessage(vehicle->viewport, format, args);
        if (impactPosition)
            explodeVehicle(vehicle, impactPosition);
        else
            explodeVehicle(vehicle, vehicle->transform.t);
        return 0;
    }

    remaining = vehicle->health;
    maximum = vehicle->maxHealth;
    if (remaining > maximum)
        vehicle->health = maximum;
    updateVehicleDamageAppearance(vehicle);
    if (source)
        considerDamageSourceAsTarget((ActorUpdate *)vehicle, source, damage);
    return 1;
}
