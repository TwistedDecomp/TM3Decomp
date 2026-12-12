#ifndef TM3_SCALED_POSITION_H
#define TM3_SCALED_POSITION_H

#include "common.h"

/* The GTE helper reads three signed halfwords from each input and returns out. */
s16 *gteAddScaledVec16To16Q12(s16 *out, s32 scale, const s16 *direction, const s16 *base);
s16 *gteScaleVec16To16Q12(s16 *out, s32 scale, const s16 *direction);

s32 *gteScaleVec16To32(s32 *output, s32 scale, const s16 *direction);
s32 *gteScaleVec16To32Q12(s32 *output, s32 scale, const s16 *direction);
s32 *gteAddScaledVec16To32Q12(s32 *output, s32 scale, const s16 *direction, const s32 *base);

#endif
