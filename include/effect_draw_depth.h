#ifndef EFFECT_DRAW_DEPTH_H
#define EFFECT_DRAW_DEPTH_H

#include "effect_position.h"
#include "gte_macros.h"

static inline s32 gteEffectDepth(const EffectPosition *pos) {
    s32 depth;
    gte_ldv0(pos);
    gte_rtv0tr();
    gte_stlvnl2(depth);
    return depth;
}

#endif
