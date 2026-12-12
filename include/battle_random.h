#ifndef TM3_BATTLE_RANDOM_H
#define TM3_BATTLE_RANDOM_H

#include "vblank.h"

static inline u32 sampleBattleRandomSeed(void) {
    u32 first = VSync(-1);
    u32 second = VSync(-1);
    u32 third = VSync(-1);
    u32 fourth = VSync(-1);
    u32 fifth = VSync(-1);
    return first * second * third * fourth * fifth;
}

#endif
