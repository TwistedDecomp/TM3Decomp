#include "controller_output.h"

void initializeControllerMotors(void) {
    s32 i = 0;
    s32 one = 1;
    s32 neg = -1;
    s32 ff = 0xFF;
    volatile ControllerMotorOutput *p = controllerMotorOutputs;
    do {
        p->motorCommand[SMALL_MOTOR] = 0;
        p->motorCommand[LARGE_MOTOR] = 0;
        p->enabled = 0;
        p->needsAlignment = one;
        p->smallMotorStopFrame = neg;
        p->nextUpdateFrame = neg;
        p->rampStartFrame = neg;
        p->rampEndFrame = neg;
        p->initialValue = 0;
        p->rampStep = 0;
        p->priority = ff;
        p++;
    } while (++i < 8);
}
