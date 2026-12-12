#ifndef TM3_VEHICLE_CONTROLS_H
#define TM3_VEHICLE_CONTROLS_H

#include "vehicle_special_action.h"

enum {
    VEHICLE_GEAR_REVERSE, VEHICLE_GEAR_DISCONNECTED, VEHICLE_GEAR_FIRST,
    VEHICLE_GEAR_SECOND, VEHICLE_GEAR_THIRD, VEHICLE_GEAR_FOURTH, VEHICLE_GEAR_COUNT
};

/* Embedded at vehicle +0xF5C. The first three words are the applied drive axes. */
typedef struct {
    s32 steeringInput, throttleInput, brakeInput;
    s32 reverseHeld;
    s32 gearIndex;
    s32 weaponFireRequested, machineGunTriggerHeld;
    s32 turboActive, rearBrakeHeld;
    s32 selectedWeapon;
    u8 reservedF84[4];
    u8 fieldF88, axisSourceFlags;
    s16 controllerScale[8];
    u8 reservedF9A[2];
    s32 specialAction;
    VehicleButtonPress buttonHistory[5];
} VehicleControl;

#endif
