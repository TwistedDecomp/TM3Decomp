#ifndef TM3_CONTROLLER_OUTPUT_H
#define TM3_CONTROLLER_OUTPUT_H

#include "common.h"

enum { SMALL_MOTOR, LARGE_MOTOR };

typedef struct {
    u8 motorCommand[2];
    u8 enabled;
    u8 needsAlignment;
    s32 smallMotorStopFrame;
    s32 nextUpdateFrame;
    s32 rampStartFrame;
    s32 rampEndFrame;
    s32 rampStep;
    s16 initialValue;
    s16 priority;
} ControllerMotorOutput;

typedef struct {
    u8 delay, duration, initialValue, targetValue;
    s32 priority;
} ControllerRumblePreset;

extern const ControllerRumblePreset controllerRumblePresets[38];
extern ControllerMotorOutput controllerMotorOutputs[8];

void setPlayerRumbleEnabled(s32 player, s32 enabled);
void initializeControllerMotors(void);
void resetControllerMotors(void);
void pulseSmallControllerMotor(s32 slot, s32 delay);
void rampLargeControllerMotor(s32 slot, s32 initialValue, s32 targetValue, s32 duration);
void applyControllerPreset(s32 player, s32 preset);
void triggerPlayerRumble(s32 player, s32 preset);

#endif
