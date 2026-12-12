#include "game_random.h"
#include "controller_output.h"


void pulseSmallControllerMotor(s32 slot, s32 delay) {
    ControllerMotorOutput *outputs = controllerMotorOutputs;
    ControllerMotorOutput *output = &outputs[slot];
    if (output->enabled != 0) {
        output->motorCommand[SMALL_MOTOR] = 1;
        output->smallMotorStopFrame = getBattleFrameNumber() + delay;
    }
}
