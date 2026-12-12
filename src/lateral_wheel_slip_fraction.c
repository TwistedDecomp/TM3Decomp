#include "wheel_friction.h"

s32 lateralWheelSlipFraction(s32 force, s32 slip, s32 acceleration, s32 scale) {
    return wheelSlipFraction((u32)force + acceleration, slip, scale);
}
