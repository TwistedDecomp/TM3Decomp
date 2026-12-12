#include "front_end_menus.h"

s32 classifyParticipantMenu(void *arg) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (arg == playerVehicleMenus[i]) {
            return 1;
        }
    }
    for (i = 0; i < 7; i++) {
        if (arg == opponentMenus[i]) {
            return 2;
        }
    }
    if (arg == &allyMenu.header) {
        return 3;
    }
    return 0;
}
