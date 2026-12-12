#ifndef TM3_VEHICLE_SPECIAL_ACTION_H
#define TM3_VEHICLE_SPECIAL_ACTION_H

#include "common.h"

enum { ACTION_JUMP, ACTION_FREEZE, ACTION_REAR_ATTACK, ACTION_INVISIBILITY };

enum {
    ACTION_PAD_UP = 0x1000, ACTION_PAD_RIGHT = 0x2000,
    ACTION_PAD_DOWN = 0x4000, ACTION_PAD_LEFT = 0x8000
};

typedef struct {
    u16 buttons, reserved;
    u32 frame;
} VehicleButtonPress;

typedef struct {
    const char *name;
    s32 cost;
    u32 maxFrames;
    s32 length;
    u16 buttons[6];
} VehicleSpecialAction;

extern VehicleSpecialAction vehicleSpecialActions[4];

#endif
