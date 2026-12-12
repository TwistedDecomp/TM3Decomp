#include "pickup.h"

extern s32 collectFireAmmo(u8 *entity, Pickup *pickup);
extern s32 collectPowerAmmo(u8 *entity, Pickup *pickup);
extern s32 collectHomingAmmo(u8 *entity, Pickup *pickup);
extern s32 collectRicochetAmmo(u8 *entity, Pickup *pickup);
extern s32 collectLightningAmmo(u8 *entity, Pickup *pickup);
extern s32 collectNapalmAmmo(u8 *entity, Pickup *pickup);
extern s32 collectRemoteAmmo(u8 *entity, Pickup *pickup);
extern s32 collectSpeedAmmo(u8 *entity, Pickup *pickup);
extern s32 collectRainAmmo(u8 *entity, Pickup *pickup);
extern s32 collectMortarAmmo(u8 *entity, Pickup *pickup);
extern s32 collectRadarAmmo(u8 *entity, Pickup *pickup);
extern s32 collectEyeAmmo(u8 *entity, Pickup *pickup);
extern s32 collectSpaceshipAmmo(u8 *entity, Pickup *pickup);
extern s32 refillPickupTurbo(u8 *entity, Pickup *pickup);
extern s32 declinePickup(u8 *entity, Pickup *pickup);

/* The vehicle/pickup callback passes both entity payloads through to collect. */
PickupAction pickupActions[PICKUP_KIND_COUNT] = {
    [PICKUP_HEALTH] = { collectHealthPickup, 0 },
    [PICKUP_FIRE] = { collectFireAmmo, 0 },
    [PICKUP_POWER] = { collectPowerAmmo, 0 },
    [PICKUP_HOMING] = { collectHomingAmmo, 0 },
    [PICKUP_RICOCHET] = { collectRicochetAmmo, 0 },
    [PICKUP_LIGHTNING] = { collectLightningAmmo, 0 },
    [PICKUP_NAPALM] = { collectNapalmAmmo, 0 },
    [PICKUP_REMOTE] = { collectRemoteAmmo, 0 },
    [PICKUP_SPEED] = { collectSpeedAmmo, 0 },
    [PICKUP_RAIN] = { collectRainAmmo, 0 },
    [PICKUP_MORTAR] = { collectMortarAmmo, 0 },
    [PICKUP_RADAR] = { collectRadarAmmo, 0 },
    [PICKUP_EYE] = { collectEyeAmmo, 0 },
    [PICKUP_SPACESHIP] = { collectSpaceshipAmmo, 0 },
    [PICKUP_TURBO] = { refillPickupTurbo, 0 },
    [PICKUP_HEALTH_15] = { collectHealthPickup, 0 },
    [PICKUP_DECLINED] = { declinePickup, 0 },
};
