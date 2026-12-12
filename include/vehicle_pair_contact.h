#ifndef TM3_VEHICLE_PAIR_CONTACT_H
#define TM3_VEHICLE_PAIR_CONTACT_H

#include "common.h"

/* Shared with initializeVehiclePhysics. Keep the retail link names. */
#define collisionNormalDampingQ12 D_80089B00
#define collisionTangentDampingQ12 D_80089B04
#define collisionPenetrationScale D_80089B0C

extern s32 collisionNormalDampingQ12;
extern s32 collisionTangentDampingQ12;
extern s32 collisionPenetrationScale;

/* A vehicle special can preserve either body's existing contact impulses. */
enum {
    PRESERVE_TARGET_IMPULSES = 1,
    PRESERVE_ATTACKER_IMPULSES = 2
};

#endif
