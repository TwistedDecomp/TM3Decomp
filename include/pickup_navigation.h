#ifndef TM3_PICKUP_NAVIGATION_H
#define TM3_PICKUP_NAVIGATION_H

#include "pickup_entity.h"

typedef struct {
    PickupEntity *pickup;
    s16 node, field06;
} NavigationPickup;

/* The registry contains the two health pickup kinds with a reachable height band. */
#define navigationHealthPickups D_80089D38
#define navigationHealthPickupCount D_800894D0

extern NavigationPickup navigationHealthPickups[];

extern s32 navigationHealthPickupCount;
s32 hasAvailableNavigationHealthPickup(void);
void registerNavigationPickup(PickupEntity *pickup);

#endif
