#include "menu_battle_settings.h"


s32 canPoolTournamentLives(void) {
    return menuBattleSettings.viewportCount + menuBattleSettings.linked + menuBattleSettings.additionalPlayers >= 2;
}
