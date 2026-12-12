#include "menu_battle_settings.h"
#include "controller_legend.h"
#include "input_slot.h"
#include "link_state.h"
#include "front_end_menus.h"

extern Menu *newGameModeMenus[2];
extern const ControllerLegend legendChange, legendChangeBackDone;
extern s32 classifyParticipantMenu(void *target);

/* Defined in player_menu.c. */
s32 menuPlayerIndex;

static inline void connectPlayerMenus(void) {
    s32 player, i;

    for (player = 0; player < menuBattleSettings.viewportCount - 1; ++player) {
        for (i = 0; i < playerVehicleMenus[player]->count; ++i) {
            if (classifyParticipantMenu(playerVehicleMenus[player]->entries[i].target) ||
                playerVehicleMenus[player]->entries[i].target == &frontEndExitTarget) {
                playerVehicleMenus[player]->entries[i].target = playerVehicleMenus[player + 1];
            }
        }
        if (player > 0)
            playerVehicleMenus[player]->parent = playerVehicleMenus[player - 1];
    }
    for (i = 0; i < playerVehicleMenus[player]->count; ++i) {
        if (classifyParticipantMenu(playerVehicleMenus[player]->entries[i].target) ||
            playerVehicleMenus[player]->entries[i].target == &frontEndExitTarget) {
            playerVehicleMenus[player]->entries[i].target = &frontEndExitTarget;
        }
    }
}

/*
 * Open the new-game menu. On a linked game the two consoles first exchange
 * the rules, the player counts, the difficulty and the active controller's
 * input. Any failed exchange leaves the menu in its unlinked form. The menu
 * entries, their parents and the per-player menus are then chained to suit.
 */
void updateNewGameMenu(void) {
    InputSlot remote;
    s32 failed = 0;

    menuBattleSettings.resumeFromPassword = 0;
    playerVehicleMenus[0]->entries[0].instructions = &legendChangeBackDone;
    newGameMenu.header.parent = &mainMenu.header;
    clampLocalPlayerSettings();
    if (getLinkRole() != LINK_OFFLINE) {
        BattleState *state = &menuBattleSettings;
        s32 rulesStatus, playerStatus, difficultyStatus, inputStatus;
        u32 sendBytes, receiveBytes;

        {
            u32 send = getLinkRole() == LINK_HOST ? sizeof(state->eliminationMode) : 0;
            u32 receive = getLinkRole() != LINK_HOST ? sizeof(state->eliminationMode) : 0;

            rulesStatus = transferLinkBlock(&state->eliminationMode, send, &state->eliminationMode, receive);
        }
        if (rulesStatus != 1)
            goto exchangeFailed;
        playerStatus = transferLinkBlock(&state->viewportCount, 4, &state->linked, 4);
        if (playerStatus != 1)
            goto exchangeFailed;
        {
            u32 send = getLinkRole() == LINK_HOST ? sizeof(state->difficulty) : 0;
            u32 receive = getLinkRole() != LINK_HOST ? sizeof(state->difficulty) : 0;

            difficultyStatus = transferLinkBlock(&state->difficulty, send, &state->difficulty, receive);
        }
        if (difficultyStatus != 1)
            goto exchangeFailed;

        sendBytes = getLinkRole() == LINK_HOST ? sizeof(remote) : 0;
        receiveBytes = getLinkRole() != LINK_HOST ? sizeof(remote) : 0;
        inputStatus = transferLinkBlock(&controllerInputSlots[menuPlayerIndex], sendBytes, &remote, receiveBytes);
        if (inputStatus != difficultyStatus)
            goto exchangeFailed;
        clampLocalPlayerSettings();
        if (getLinkRole() == LINK_CLIENT) {
            newGameMenu.header.parent = 0;
            if (remote.flagsA & 0x40) {
                controllerInputSlots[menuPlayerIndex].flagsA |= 0x40;
            } else if (remote.buttons & 0x10) {
                controllerInputSlots[menuPlayerIndex].idleFrames = 0;
                controllerInputSlots[menuPlayerIndex].inputFlags |= 0x10;
                controllerInputSlots[menuPlayerIndex].buttons |= 0x10;
                newGameMenu.header.parent = &mainMenu.header;
            }
        }
        goto updateEntries;
exchangeFailed:
        failed = 1;
    }
updateEntries:
    /* The receiving console shows CHANGE and links to PLAYER 1 on remote confirmation. */
    {
        s32 i;

        for (i = 0; i < newGameMenu.header.count; ++i) {
            if (getLinkRole() != LINK_CLIENT || failed) {
                if (newGameMenu.entries[i].instructions == &legendChange)
                    newGameMenu.entries[i].instructions = &legendChangeBackDone;
                if (newGameMenu.entries[i].instructions == &legendChangeBackDone) {
                    newGameMenu.entries[i].target = newGameModeMenus[menuBattleSettings.eliminationMode];
                }
            } else {
                if (newGameMenu.entries[i].instructions == &legendChangeBackDone)
                    newGameMenu.entries[i].instructions = &legendChange;
                if (newGameMenu.entries[i].instructions == &legendChange) {
                    if (remote.flagsA & 0x40)
                        newGameMenu.entries[i].target = playerVehicleMenus[0];
                    else
                        newGameMenu.entries[i].target = 0;
                }
            }
        }
    }
    if (getLinkRole() != LINK_CLIENT) {
        playerVehicleMenus[0]->parent = newGameModeMenus[menuBattleSettings.eliminationMode];
        if (getLinkRole() == LINK_OFFLINE) {
            newGameModeMenus[menuBattleSettings.eliminationMode]->parent = &newGameMenu.header;
        } else {
            newGameModeMenus[menuBattleSettings.eliminationMode]->parent = &mainMenu.header;
        }
    } else {
        playerVehicleMenus[0]->parent = &mainMenu.header;
    }
    connectPlayerMenus();
}
