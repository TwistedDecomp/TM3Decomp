#include "game_random.h"
#include "common.h"

u32 gameRandomState = 0;

s32 nextGameRandom(void) {
    gameRandomState = gameRandomState * 0x41C64E6D + 0x3039;

    return (gameRandomState >> 16) & 0x7FFF;
}

void setGameRandomState(u32 seed) {
    gameRandomState = seed;
}

u32 getGameRandomState(void) {
    return gameRandomState;
}
