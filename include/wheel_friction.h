#ifndef TM3_WHEEL_FRICTION_H
#define TM3_WHEEL_FRICTION_H

#include "rounded_multiply.h"

s32 wheelSlipFraction(s32 acceleration, s32 slip, s32 scale);
s32 lateralWheelSlipFraction(s32 force, s32 slip, s32 acceleration, s32 scale);
s32 longitudinalWheelSlipFraction(s32 force, s32 slip, s32 torque, s32 acceleration, s32 scale, s32 radius);

static inline s32 longitudinalWheelAcceleration(s32 force, s32 torque, s32 acceleration, s32 radius) {
    s32 drive = multiplyShiftRounded((u32)torque * 2, 0x40000 / radius, 18);
    return (u32)acceleration + (u32)force * 3 + drive;
}

#endif
