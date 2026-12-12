#include "wheel_friction.h"

s32 longitudinalWheelSlipFraction(s32 force, s32 slip, s32 torque, s32 acceleration, s32 scale, s32 radius) {
    s32 total = longitudinalWheelAcceleration(force, torque, acceleration, radius);
    return wheelSlipFraction(total, slip, scale);
}
