#ifndef TM3_GAME_RANDOM_H
#define TM3_GAME_RANDOM_H

#include "common.h"

/* The generator returns bits 16 through 30. Link synchronization compares the full state. */
s32 nextGameRandom(void);
void setGameRandomState(u32 seed);
u32 getGameRandomState(void);
s32 getBattleFrameNumber(void);

#endif
