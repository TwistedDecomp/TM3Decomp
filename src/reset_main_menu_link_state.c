#include "link_state.h"
#include "menu_battle_settings.h"

void resetMainMenuLinkState(void) {
    menuBattleSettings.linked = 0;
    setLinkRole(LINK_OFFLINE);
}
