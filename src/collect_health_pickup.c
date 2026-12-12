#include "battle_state.h"
#include "map_settings.h"
#include "pickup_entity.h"
#include "vehicle_health.h"

static inline void scheduleHealthRespawn(Pickup *pickup, s16 scale,
                                        const BattleState *battle, s32 count) {
    PickupEntity *item = (PickupEntity *)pickup;
    const PickupSpawn *spawn = item->spawn;
    u32 product = (u32)scale * spawn->respawnFactor;
    s32 duration = (s32)(product * battle->rosterCount) / count;
    s32 rounded = (s32)((u32)duration + 0x800);

    item->respawnTime = (u32)(u16)(rounded >> 12) * 30;
}

s32 collectHealthPickup(u8 *vehicle, Pickup *pickup) {
    VehicleVitals *vitals = (VehicleVitals *)vehicle;
    s32 health = (s32)((u32)vitals->maxHealth * pickup->amount) / 100;
    const BattleState *battle = &gBattleState;
    u32 difference;
    s32 count, normalCount;

    /* The retail clamp subtracts in 32 bits before testing the sign. */
    difference = 1u - (u32)battle->vehicleCount;
    count = (s32)(1u - (difference & ((s32)difference >> 31)));
    normalCount = count;
    if (battle->difficulty == 2) {
        scheduleHealthRespawn(pickup, activeMapSettings->hardHealthRespawn, battle, count);
    } else {
        scheduleHealthRespawn(pickup, activeMapSettings->healthRespawn, battle, normalCount);
    }
    applyVehicleDamage(vitals, 0, -health, 0, 0);
    return 1;
}
