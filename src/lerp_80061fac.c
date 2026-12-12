#include "spu_pitch.h"

u32 _spu_2pitch(s32 base, u32 steps) {
    return interpolateSpuPitch((u32)base, steps);
}
