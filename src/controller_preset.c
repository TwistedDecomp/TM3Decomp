#include "input_slot.h"
#include "controller_output.h"

void applyControllerPreset(s32 player, s32 index) {
    InputSlot *inputs = controllerInputSlots;
    s32 address = (u8)inputs[player].portAddress;
    s32 slot = ((s8)address >> 4) * 4 + (address & 15);
    const ControllerRumblePreset *presets = controllerRumblePresets;
    const ControllerRumblePreset *preset = &presets[index];

    if (preset->delay != 0) {
        pulseSmallControllerMotor(slot, preset->delay);
    }
    if (preset->duration != 0) {
        ControllerMotorOutput *outputs = controllerMotorOutputs;
        ControllerMotorOutput *output = &outputs[slot];
        if (output->priority >= preset->priority) {
            output->priority = preset->priority;
            rampLargeControllerMotor(slot, preset->initialValue, preset->targetValue, preset->duration);
        }
    }
}
