#ifndef TM3_MENU_BATTLE_SETTINGS_H
#define TM3_MENU_BATTLE_SETTINGS_H

#include "battle_state.h"

#define menuBattleSettings D_800D26E0
extern BattleState menuBattleSettings;
s32 getLocalPlayerChoiceLimit(void);
void clampLocalPlayerSettings(void);

#endif
