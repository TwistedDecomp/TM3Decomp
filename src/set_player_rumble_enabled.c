#include "controller_output.h"
#include "input_slot.h"

void setPlayerRumbleEnabled(s32 player, s32 enabled) {
    InputSlot *inputs = controllerInputSlots;
    s32 address = (u8)inputs[player].portAddress;
    ControllerMotorOutput *outputs = controllerMotorOutputs;
    s32 slot = ((s8)address >> 4) * 4 + (address & 15);

    outputs[slot].enabled = enabled;
}
