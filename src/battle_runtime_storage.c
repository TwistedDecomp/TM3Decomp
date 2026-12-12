/* Startup clears these NOLOAD objects in RAM. */
#include "controller_legend.h"
#include "controller_output.h"
#include "input_slot.h"
#include "player_view.h"
#include "disc_file.h"
#include "hud_message_queue.h"
#include "cd_playlist.h"
#include "menu_battle_settings.h"
#include "link_state.h"
#include "menu_primitives.h"

#define STORAGE(name) __attribute__((section(".runtime." #name)))

RenderBuffer renderBuffers[2] STORAGE(renderBuffers) = { 0 };
ControllerPortPacket controllerPortPackets[CONTROLLER_PORTS] STORAGE(controllerPortPackets) = { 0 };
ControllerMotorOutput controllerMotorOutputs[8] STORAGE(controllerMotorOutputs) = { 0 };
InputSlot controllerInputSlots[CONTROLLER_SLOTS] STORAGE(controllerInputSlots) = { 0 };
PlayerView playerViews[5] STORAGE(playerViews) = { 0 };
u32 discReadPollCount STORAGE(discReadPollCount) = { 0 };
HudMessageQueue hudMessageQueues[HUD_MESSAGE_PLAYERS] STORAGE(hudMessageQueues) = { 0 };
CdPlaylist cdAudioPlaylist STORAGE(cdAudioPlaylist) = { 0 };
CdlLOC cdTrackTable[CD_TOC_LOCATIONS] STORAGE(cdTrackTable) = { 0 };
BattleState menuBattleSettings STORAGE(menuBattleSettings) = { 0 };
BattleState gBattleState STORAGE(gBattleState) = { 0 };
LinkState linkSession STORAGE(linkSession) = { 0 };
BattleOptions savedMenuOptions STORAGE(savedMenuOptions) = { 0 };
BattleParticipantSettings savedMenuParticipantSettings[4] STORAGE(savedMenuParticipantSettings) = { 0 };
MenuCornerColor menuCornerColors[4] STORAGE(menuCornerColors) = { 0 };
