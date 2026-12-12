#include "menu_battle_settings.h"
#include "input_slot.h"

extern void setMenuDisplayPosition(s32 a, s32 b);

void adjustMenuScreenPosition(void) {
    if (controllerInputSlots[0].inputFlags & 0x1000) {
        BattleState *state = &menuBattleSettings;
        if (state->options.screenY > 0) {
            state->options.screenY -= 1;
        }
    }
    if (controllerInputSlots[0].inputFlags & 0x4000) {
        BattleState *state = &menuBattleSettings;
        if (state->options.screenY < 0xC) {
            state->options.screenY += 1;
        }
    }
    if (controllerInputSlots[0].inputFlags & 0x8000) {
        BattleState *state = &menuBattleSettings;
        if (state->options.screenX >= -0xB) {
            state->options.screenX -= 1;
        }
    }
    if (controllerInputSlots[0].inputFlags & 0x2000) {
        BattleState *state = &menuBattleSettings;
        if (state->options.screenX < 0xC) {
            state->options.screenX += 1;
        }
    }
    {
        BattleState *state = &menuBattleSettings;
        setMenuDisplayPosition(state->options.screenX, state->options.screenY);
    }
}
