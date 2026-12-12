#include "game_random.h"
#include "actor_update.h"
#include "vehicle_weapons.h"
#include "battle_state.h"
#include "entity_spawn.h"
#include "vehicle_health.h"
#include "hud_message_queue.h"
#include "input_slot.h"
#include "octagonal_distance.h"

extern const char noTurboEnergyText[];
extern const char specialEnergyFormat[];

/* Paired bits arbitrate digital and analog commands on the 0x73 pad. */
enum {
    DIGITAL_STEER = 0x01, ANALOG_STEER = 0x02,
    DIGITAL_THROTTLE = 0x04, ANALOG_THROTTLE = 0x08,
    DIGITAL_BRAKE = 0x10, ANALOG_BRAKE = 0x20
};

#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

static inline s32 branchlessMin(s32 a, s32 b) {
    s32 d = a - b;
    return (d & (d >> 31)) + b;
}

static inline s32 signOf(s32 v) {
    return (v > 0) - (v < 0);
}

static inline s32 stepSteering(s32 cur, s32 target, s32 step, s32 dir) {
    return cur + dir * branchlessMin(step, axisMagnitude(target - cur));
}

static inline void readAnalogControls(VehicleControl *ctrl, const InputSlot *input,
                                      const BindingProfile *profile) {
    s32 delta, deadZone, second;
    s32 center, brakeRaw;

    switch (input->packetType) {
    case 0x23:
        center = profile->channels[0][0];
        delta = input->analog.bytes[0] - center;
        deadZone = profile->channels[0][1];
        if (axisMagnitude(delta) <= deadZone)
            delta = 0;
        else
            delta -= signOf(delta) * deadZone;
        ctrl->steeringInput = (delta * ctrl->controllerScale[0] + 0x800) >> 12;
        ctrl->steeringInput = CLAMP(ctrl->steeringInput, -16, 16);

        if ((s16)profile->reserved0 != 1) {
            center = input->analog.bytes[1];
            brakeRaw = input->analog.bytes[2];
        } else {
            center = input->analog.bytes[2];
            brakeRaw = input->analog.bytes[1];
        }

        if (!(ctrl->axisSourceFlags & DIGITAL_THROTTLE)) {
            ctrl->throttleInput = (center * ctrl->controllerScale[2] + 0x800) >> 12;
            if (ctrl->throttleInput > 15)
                ctrl->throttleInput = 15;
            ctrl->axisSourceFlags &= ~(DIGITAL_THROTTLE | ANALOG_THROTTLE);
            if (ctrl->throttleInput)
                ctrl->axisSourceFlags |= ANALOG_THROTTLE;
        }
        ctrl->brakeInput = (brakeRaw * ctrl->controllerScale[5] + 0x800) >> 12;
        if (ctrl->brakeInput > 15)
            ctrl->brakeInput = 15;
        break;

    case 0x73:
        if (!(ctrl->axisSourceFlags & DIGITAL_STEER)) {
            center = profile->channels[2][0];
            delta = input->analog.bytes[2] - center;
            deadZone = profile->channels[2][1];
            if (axisMagnitude(delta) <= deadZone)
                delta = 0;
            else
                delta -= signOf(delta) * deadZone;
            ctrl->steeringInput = (delta * ctrl->controllerScale[1] + 0x800) >> 12;
            ctrl->steeringInput = CLAMP(ctrl->steeringInput, -16, 16);
            ctrl->axisSourceFlags &= ~(DIGITAL_STEER | ANALOG_STEER);
            if (ctrl->steeringInput)
                ctrl->axisSourceFlags |= ANALOG_STEER;
        }
        if (!(ctrl->axisSourceFlags & DIGITAL_THROTTLE)) {
            center = profile->channels[0][0];
            deadZone = profile->channels[0][1];
            delta = center - input->analog.bytes[0] - deadZone;
            center = profile->channels[1][0];
            deadZone = profile->channels[1][1];
            second = center - input->analog.bytes[1] - deadZone;
            if (delta >= second)
                ctrl->throttleInput = (delta * ctrl->controllerScale[3] + 0x800) >> 12;
            else
                ctrl->throttleInput = (second * ctrl->controllerScale[4] + 0x800) >> 12;
            ctrl->throttleInput = CLAMP(ctrl->throttleInput, 0, 15);
            ctrl->axisSourceFlags &= ~(DIGITAL_THROTTLE | ANALOG_THROTTLE);
            if (ctrl->throttleInput)
                ctrl->axisSourceFlags |= ANALOG_THROTTLE;
        }
        if (!(ctrl->axisSourceFlags & DIGITAL_BRAKE)) {
            center = profile->channels[0][0];
            deadZone = profile->channels[0][1];
            delta = input->analog.bytes[0] - center - deadZone;
            center = profile->channels[1][0];
            deadZone = profile->channels[1][1];
            second = input->analog.bytes[1] - center - deadZone;
            if (delta >= second)
                ctrl->brakeInput = (delta * ctrl->controllerScale[6] + 0x800) >> 12;
            else
                ctrl->brakeInput = (second * ctrl->controllerScale[7] + 0x800) >> 12;
            ctrl->brakeInput = CLAMP(ctrl->brakeInput, 0, 15);
            ctrl->axisSourceFlags &= ~(DIGITAL_BRAKE | ANALOG_BRAKE);
            if (ctrl->brakeInput)
                ctrl->axisSourceFlags |= ANALOG_BRAKE;
        }
        break;
    }
}

void updateVehicleInput(ActorUpdate *actor) {
    VehicleVitals *vehicle = (VehicleVitals *)actor;
    s32 viewport = vehicle->viewport;
    InputSlot *input = &controllerInputSlots[viewport];
    BindingProfile *profile = &gBattleState.participants[viewport].settings.bindings[input->bindingProfile];
    VehicleControl *ctrl = &vehicle->controls;

    readAnalogControls(ctrl, input, profile);

    profile = &gBattleState.participants[viewport].settings.bindings[input->bindingProfile];
    ctrl->reverseHeld = (input->inputFlags & profile->buttons[BIND_REVERSE]) != 0;

    if (input->packetType != 0x23) {
        if (input->packetType == 0x41 || (input->packetType == 0x73 && !(ctrl->axisSourceFlags & ANALOG_STEER))) {
            s32 maxSteer = 16;
            s32 minSteer = -16;
            if ((input->inputFlags & profile->buttons[BIND_STEER_LEFT]) && ctrl->steeringInput <= 0) {
                if (ctrl->steeringInput > minSteer)
                    ctrl->steeringInput = stepSteering(ctrl->steeringInput, minSteer, 1, -1);
                else
                    ctrl->steeringInput = stepSteering(ctrl->steeringInput, minSteer, 2, 1);
            } else if ((input->inputFlags & profile->buttons[BIND_STEER_RIGHT]) && ctrl->steeringInput >= 0) {
                if (ctrl->steeringInput < maxSteer)
                    ctrl->steeringInput = stepSteering(ctrl->steeringInput, maxSteer, 1, 1);
                else
                    ctrl->steeringInput = stepSteering(ctrl->steeringInput, maxSteer, 2, -1);
            } else {
                s32 diff = -ctrl->steeringInput;
                ctrl->steeringInput = stepSteering(ctrl->steeringInput, 0, 2, signOf(diff));
            }
            ctrl->axisSourceFlags &= ~(DIGITAL_STEER | ANALOG_STEER);
            if (ctrl->steeringInput)
                ctrl->axisSourceFlags |= DIGITAL_STEER;
        }

        if (input->packetType == 0x41 || (input->packetType == 0x73 && !(ctrl->axisSourceFlags & ANALOG_THROTTLE))) {
            if ((input->inputFlags & profile->buttons[BIND_THROTTLE]) || ctrl->reverseHeld)
                ctrl->throttleInput = 15;
            else
                ctrl->throttleInput = 0;
            ctrl->axisSourceFlags &= ~(DIGITAL_THROTTLE | ANALOG_THROTTLE);
            if (ctrl->throttleInput)
                ctrl->axisSourceFlags |= DIGITAL_THROTTLE;
        }

        if (input->packetType == 0x41 || (input->packetType == 0x73 && !(ctrl->axisSourceFlags & ANALOG_BRAKE))) {
            if (input->inputFlags & profile->buttons[BIND_BRAKE]) {
                ctrl->brakeInput++;
                if (ctrl->brakeInput > 15)
                    ctrl->brakeInput = 15;
            } else {
                ctrl->brakeInput = 0;
            }
            ctrl->axisSourceFlags &= ~(DIGITAL_BRAKE | ANALOG_BRAKE);
            if (ctrl->brakeInput)
                ctrl->axisSourceFlags |= DIGITAL_BRAKE;
        }
    } else {
        if (!(ctrl->axisSourceFlags & ANALOG_THROTTLE)) {
            if (ctrl->reverseHeld)
                ctrl->throttleInput = 15;
            else
                ctrl->throttleInput = 0;
            ctrl->axisSourceFlags &= ~(DIGITAL_THROTTLE | ANALOG_THROTTLE);
            if (ctrl->throttleInput)
                ctrl->axisSourceFlags |= DIGITAL_THROTTLE;
        }
    }

    if (input->buttons & profile->buttons[BIND_REVERSE])
        ctrl->gearIndex = VEHICLE_GEAR_REVERSE;
    if (ctrl->reverseHeld)
        ctrl->gearIndex = VEHICLE_GEAR_REVERSE;
    else if (ctrl->gearIndex == VEHICLE_GEAR_REVERSE)
        ctrl->gearIndex = VEHICLE_GEAR_FIRST;

    if (input->inputFlags & profile->buttons[BIND_MACHINE_GUN])
        ctrl->machineGunTriggerHeld = 1;
    else
        ctrl->machineGunTriggerHeld = 0;

    if (input->buttons & profile->buttons[BIND_FIRE_WEAPON])
        ctrl->weaponFireRequested = 1;
    else
        ctrl->weaponFireRequested = 0;

    if (input->inputFlags & profile->buttons[BIND_TURBO]) {
        if (vehicle->turboEnergy > 0) {
            ctrl->turboActive = 1;
        } else {
            if (input->buttons & profile->buttons[BIND_TURBO])
                queueHudMessage(vehicle->viewport, noTurboEnergyText);
            ctrl->turboActive = 0;
        }
    } else {
        ctrl->turboActive = 0;
    }

    if (input->inputFlags & profile->buttons[BIND_REAR_BRAKE])
        ctrl->rearBrakeHeld = 1;
    else
        ctrl->rearBrakeHeld = 0;

    if (input->buttons & profile->buttons[BIND_NEXT_WEAPON])
        cycleSelectedWeapon((VehicleArsenal *)vehicle, 1);
    if (input->buttons & profile->buttons[BIND_PREVIOUS_WEAPON])
        cycleSelectedWeapon((VehicleArsenal *)vehicle, -1);

    ctrl->specialAction = -1;
    if (input->buttons && !vehicle->frozenFrames) {
        s32 i, action, matched, start;

        for (i = 0; i < 4; i++)
            ctrl->buttonHistory[i] = ctrl->buttonHistory[i + 1];
        ctrl->buttonHistory[i].buttons = input->buttons;
        ctrl->buttonHistory[i].frame = getBattleFrameNumber();

        for (action = 0; action < 4; action++) {
            matched = 0;
            start = 0;
            for (i = 0; i < 5; i++) {
                if (ctrl->buttonHistory[i].buttons == vehicleSpecialActions[action].buttons[matched]) {
                    matched++;
                    if (matched >= vehicleSpecialActions[action].length) {
                        if (ctrl->buttonHistory[i].frame - ctrl->buttonHistory[start].frame <= vehicleSpecialActions[action].maxFrames) {
                            ctrl->specialAction = action;
                            goto action_found;
                        }
                        matched = 0;
                        i = start++;
                    }
                } else {
                    matched = 0;
                    i = start++;
                }
            }
        }
    action_found:
        if (ctrl->specialAction != -1) {
            for (i = 4; i >= 0; i--)
                ctrl->buttonHistory[i].buttons = 0;
            if (vehicleSpecialActions[action].cost > vehicle->specialEnergy) {
                ctrl->specialAction = -1;
                queueHudMessage(vehicle->viewport, specialEnergyFormat, vehicleSpecialActions[action].name);
            } else {
                vehicle->specialEnergy -= vehicleSpecialActions[ctrl->specialAction].cost;
            }
        }
    }

    vehicle->currentTarget = selectVehicleAimTarget((struct BattleVehicle *)vehicle, &vehicle->transform);
}
