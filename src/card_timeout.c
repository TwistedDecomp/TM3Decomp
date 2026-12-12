#include "card_state.h"

#include "battle_state.h"
s32 cardSaveWaitTicks = 0;

s32 canSelectCardSave(void) {
    s32 ticks, mode;
    if (cardSlotTitle(0) != (u8 *)-1) {
    reset:
        cardSaveWaitTicks = 0;
        return 1;
    }
    if (getCardFormatState() == CARD_UNFORMATTED) {
        goto reset;
    }

    ticks = cardSaveWaitTicks + 1;
    mode = gBattleState.battleMode;
    cardSaveWaitTicks = ticks;
    if (mode != 2) {
        if (ticks < 61) {
            return 1;
        }
    } else if (ticks < 41) {
        goto withinTimeout;
    }
    return 0;

withinTimeout:
    return 1;
}
