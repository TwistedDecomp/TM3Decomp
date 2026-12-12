#include "battle_state.h"

extern s32 adjustMenuChoice(s32 a, s32 b, s32 c, s32 d);
extern void previewMenuDithering(s32 a);

void updateDitherChoice(void) {
    BattleState *battle = &gBattleState;
    s32 old = battle->options.drawDither;
    s32 new = adjustMenuChoice(old, 0, 1, 1);
    battle->options.drawDither = new;
    if (new != old) {
        previewMenuDithering(new);
    }
}
