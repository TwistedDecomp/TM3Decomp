#include "game_random.h"
#include "controller_output.h"


void rampLargeControllerMotor(s32 idx, s32 val, s32 target, s32 dur) {
    ControllerMotorOutput *slots = controllerMotorOutputs;
    ControllerMotorOutput *p = &slots[idx];
    ControllerMotorOutput *currentSlots;
    ControllerMotorOutput *q;
    s32 frame;

    if (p->enabled != 0) {
        p->motorCommand[LARGE_MOTOR] = val;
        p->initialValue = val;
        if (dur > 0) {
            p->rampStep = ((target - val) << 12) / dur;
        } else {
            p->rampStep = 0;
        }
        frame = getBattleFrameNumber();
        currentSlots = controllerMotorOutputs;
        q = &currentSlots[idx];
        q->rampStartFrame = frame;
        if (dur >= 2) {
            q->nextUpdateFrame = getBattleFrameNumber() + 1;
            q->rampEndFrame = getBattleFrameNumber() + dur;
        } else {
            s32 t = getBattleFrameNumber() + dur;
            q->rampEndFrame = t;
            q->nextUpdateFrame = t;
        }
    }
}
