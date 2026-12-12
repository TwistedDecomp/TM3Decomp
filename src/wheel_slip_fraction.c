#include "rounded_multiply.h"
#include "wheel_friction.h"

s32 wheelSlipFraction(s32 acceleration, s32 slip, s32 scale) {
    s32 divisor = multiplyShiftRounded(acceleration, scale, 18);
    s32 fraction;

    if (divisor != 0) {
        fraction = multiplyShiftRounded(0u - (u32)slip, 0x40000000 / divisor, 12);
        if (fraction < 0) {
            return 0x40000;
        }
        return fraction;
    } else {
        fraction = (slip != 0) << 18;
    }
    return fraction;
}
