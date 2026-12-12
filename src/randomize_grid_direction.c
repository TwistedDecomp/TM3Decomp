#include "game_random.h"
#include "grid_entity.h"

void randomizeGridDirection(EffectPosition *direction) {
    direction->x = 0x3FF - (nextGameRandom() & 0x7FF);
    direction->y = 0xFF - (nextGameRandom() & 0x1FF);
    direction->z = 0x3FF - (nextGameRandom() & 0x7FF);
}
