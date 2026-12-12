#include "game_random.h"
#include "common.h"


void generatePasswordButtons(u16 *buttons, s32 seed) {
    u32 previousSeed = getGameRandomState();
    s32 count;
    s32 scanStart;
    s32 index;
    u16 button;

    setGameRandomState(seed);
    count = 0;

    do {
        do {
            button = 1 << (nextGameRandom() & 15);
            scanStart = 0;
            for (index = scanStart; index < count; index++) {
                /* Retail counts prior buttons without comparing them. Repeats are valid. */
            }
        } while (scanStart || button == 0x200 || button == 0x400);
        buttons[count++] = button;
    } while (count < 5);
    buttons[count] = 0;
    setGameRandomState(previousSeed);
}
