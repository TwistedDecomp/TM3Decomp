#ifndef TM3_PICKUP_H
#define TM3_PICKUP_H

#include "common.h"

enum { PICKUP_HIDDEN, PICKUP_WAITING_TO_RESPAWN, PICKUP_AVAILABLE };

enum PickupKind {
    PICKUP_HEALTH,
    PICKUP_FIRE,
    PICKUP_POWER,
    PICKUP_HOMING,
    PICKUP_RICOCHET,
    PICKUP_LIGHTNING,
    PICKUP_NAPALM,
    PICKUP_REMOTE,
    PICKUP_SPEED,
    PICKUP_RAIN,
    PICKUP_MORTAR,
    PICKUP_RADAR,
    PICKUP_EYE,
    PICKUP_SPACESHIP,
    PICKUP_TURBO,
    PICKUP_HEALTH_15,
    PICKUP_DECLINED,
    PICKUP_KIND_COUNT
};

typedef struct {
    u8 kind, state;
    u16 amount;
    u16 timer;
} Pickup;

typedef struct {
    s32 (*collect)(u8 *entity, Pickup *pickup);
    s32 reserved;
} PickupAction;

extern PickupAction pickupActions[PICKUP_KIND_COUNT];
s32 collectHealthPickup(u8 *vehicle, Pickup *pickup);
s32 collectWeaponAmmo(u8 *entity, Pickup *pickup, s32 slot);

#endif
