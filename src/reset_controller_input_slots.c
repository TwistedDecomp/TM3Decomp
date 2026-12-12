#include "input_slot.h"
#include "controller_output.h"

void resetControllerInputSlots(void) {
    s32 i = 0;
    volatile InputSlot *p = controllerInputSlots;
    do {
        p->inputFlags = 0;
        p->previousButtons = 0;
        p->buttons = 0;
        p->idleFrames = 0;
        p->flagsA = 0;
        p++;
    } while (++i < CONTROLLER_SLOTS);
    initializeControllerMotors();
}
