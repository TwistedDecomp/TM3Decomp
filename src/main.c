#include "vehicle_spawn.h"
#include "game_random.h"
#include "entity_storage.h"
#include "frame_sync.h"
#include "heap_block.h"
#include "spu_voice.h"
#include "tim_image.h"
#include "font_data.h"
/*
 * Mixed-source main. The game logic is C. The instructions that move the
 * stack to the scratchpad and back come from the two macros in
 * scratchpad_stack.h, which is why this function is recorded as mixed source
 * and not as assembly-free C. See docs/BYTE_MATCH_AUDIT.md.
 */
#include "text_render.h"
#include "map_settings.h"
#include "cd_playlist.h"
#include "pause_menu.h"
#include "player_menu.h"
#include "controller_output.h"
#include "gpu_environment.h"
#include "interrupt_callbacks.h"
#include "draw_sync.h"
#include "disc_file.h"
#ifdef TM3_OPM17
#include "disc_callback.h"
#endif
#include "movie_overlay.h"
#include "battle_state.h"
#include "link_state.h"
#include "hud_message_queue.h"
#include "entity_voice.h"
#include "vblank.h"
#include "scratchpad_stack.h"

#if defined(TM3_US_10) || defined(TM3_OPM17)
/* The original disc installs the two non-trapping sums before MSC02 runs. */
extern const u32 sumT3T4T5[];
extern u32 vectorNormalSumInstructions[];
extern void FlushCache(void);
#endif

extern void spawnMapEntities(void);
extern void roundExitNoop(void);
extern void drawActivePlayerViews(void);
extern void scheduleLinkErrorExit(s32 reason);
extern void loadBattleAssets(void);
extern void stepEntityListsAndCollisions(void);
extern void InitCARD(s32 mode);
extern void StartCARD(void);
extern s32 ResetGraph(s32 mode); /* ResetGraph */
extern void InitGeom(void); /* InitGeom */
extern void uploadNextTextureFrame(void);
extern void initializeWeaponTables(void);
extern void initializeNavigationBindings(void);

extern const char waitingForText[]; /* "WAITING FOR" */
extern const char otherConsoleText[]; /* "OTHER CONSOLE" */
/* Frame counter. The strong definition and its initial zero are in get_battle_frame_number.c. */
s32 battleFrameNumber;
extern s8 pausedControllerPorts[4];
extern ControllerLegend legendQuit;

extern void clearImageAndSync(s16 x, s16 y, s16 width, s16 height, s32 r, s32 g, s32 b);

static inline void clearVideoMemory(void) {
    clearImageAndSync(0, 0, 0x400, 0x200, 0, 0, 0);
}

#ifdef TM3_OPM17
typedef struct {
    s32 mode;
    s32 seconds;
    s32 firstTrack;
    s32 directorySector;
} DemoLaunch;
extern const char launchModeText[], launchDirectoryText[], launchAudioTrackText[], launchNoAudioText[];
extern void waitDemoDisplay(s32 duration);
extern void SpuQuit(void);
extern void CdFlush(void);
extern s32 printf(const char *format, ...);

int main(int argc, DemoLaunch *launch) {
    s32 loadingImageIndex = DISC_LEGAL_IMAGE;
    s32 mode = launch->mode;
    s32 timeout = launch->seconds * 30;
    s32 firstTrack = launch->firstTrack;
    s32 sectorOffset;
    s32 directory = launch->directorySector;
#else
int main(void) {
#endif
    DisplayEnv displayEnv;
    DrawEnvironment drawEnv;
    s32 remoteRequest;
    s32 localFrame;
    s32 remoteFrame;
    s32 localRandomState;
    s32 remoteRandomState;
    RenderBuffer *frameBuffer;
#ifndef TM3_OPM17
    s32 loadingImageIndex;
#endif
    u16 requestPressed;
    RenderBuffer *buffer;
    s32 track;
    s32 lastTrack;
    s32 inputIndex;
    s32 player;
    s32 toggleFrame;
    s32 page;
    s32 renderFrame;
    s32 packetIndex;
    s32 entityIndex;
    u32 savedStackPointer;
    BattleState *startup;
    BattleState *state;

#ifdef TM3_OPM17
    printf(launchModeText, mode, timeout / 30);
    sectorOffset = directory - 23;
    printf(launchDirectoryText, directory);
    if (firstTrack > 0)
        printf(launchAudioTrackText, firstTrack);
    else
        printf(launchNoAudioText);
    for (player = 0; player < DISC_FILE_COUNT; player++)
        CdIntToPos(CdPosToInt(&discFiles[player].location) + sectorOffset, &discFiles[player].location);
#endif
    ResetCallback();
#ifndef TM3_OPM17
    startup = &gBattleState;
#endif
    InitGeom();
#if defined(TM3_US_10) || defined(TM3_OPM17)
    vectorNormalSumInstructions[0] = sumT3T4T5[0];
    vectorNormalSumInstructions[1] = sumT3T4T5[1];
    FlushCache();
#endif
    ResetGraph(0);
    SetGraphDebug(0);
    SetDispMask(1);
    SetVideoMode(0);
    clearVideoMemory();
    InitCARD(0);
    StartCARD();
    initializeControllerPorts();
    initializeBattleSettings();
#ifdef TM3_OPM17
    if (mode == 1) {
        gBattleState.playbackMode = 0;
        gBattleState.battleMode = 0;
        gBattleState.exitReason = 1;
    }
#endif
    initializeDiscDrive();
    setCdMixVolume(0x10);
    loadAndPlayMovieOverlay(0, 0);
#ifdef TM3_OPM17
    startup = &gBattleState;
#else
    loadAndPlayMovieOverlay(1, 1);
    /* The first asset load uses disc entry 2, even if earlier rounds skipped loading. */
    loadingImageIndex = DISC_LEGAL_IMAGE;
#endif
    setCdMixVolume(startup->options.cdVolume);
    loadCdTrackTable();
    clearVideoMemory();
    setSampleVolumeScale(startup->options.soundVolume);
    for (player = 0; player < PLAYER_VIEW_COUNT; player++) {
        playerViews[player].viewChanged = 0;
        playerViews[player].viewMode = CAMERA_FAR;
    }
    for (;;) {
        state = &gBattleState;
        clearFrameSyncCallbacks();
        resetControllerMotors();
        DrawSync(0);
        clearAllEntities();
        if (state->ending != -1) {
            clearVideoMemory();
            setCdMixVolume(0x10);
            loadAndPlayMovieOverlay(state->ending, 0);
            setCdMixVolume(state->options.cdVolume);
            clearVideoMemory();
            state->ending = -1;
            state->playbackMode = 0;
            readDiscFileWithProgress(&discFiles[DISC_TITLE_IMAGE], getAlignedAssetLoadBase(), 0);
            SetDefDispEnv(&displayEnv, 0, 0, 0x140, 0xF0);
            displayEnv.screen.width = 0x100;
            displayEnv.screen.height = 0x100;
            displayEnv.screen.x = state->options.screenX;
            displayEnv.screen.y = state->options.screenY;
            PutDispEnv(&displayEnv);
            DrawSync(0);
            uploadTimImage((TimImage *)getAlignedAssetLoadBase());
        }
        prepareBattleRound();
        if (state->reloadBattleAssets != 0) {
            clearImageAndSync(0, 0xF0, 0x400, 0x110, 0, 0, 0);
            clearImageAndSync(0x280, 0, 0x180, 0x200, 0, 0, 0);
            readDiscFileWithProgress(&discFiles[loadingImageIndex], getAlignedAssetLoadBase(), 0);
            clearVideoMemory();
            uploadTimImage((TimImage *)getAlignedAssetLoadBase());
            loadingImageIndex = DISC_TITLE_IMAGE;
            loadBattleAssets();
        }
        resetGameHeap();
        setCdMixVolume(state->options.cdVolume);
#ifdef TM3_OPM17
        playCdTrackList(1, firstTrack, state->options.cdVolume);
#else
        if (state->eliminationMode == 0) {
            lastTrack = getCdAudioTrackCount();
            track = state->level - 8;
            playCdTrackList(2, setIntroTrackMixVolume, lastTrack + track, state->level);
        } else {
            if (state->battleMode == 2) {
                playCdTrackList(1, restoreMusicMixVolume, 8);
            } else {
                playCdTrackList(1, restoreMusicMixVolume, state->level);
            }
        }
#endif
        stopAllSampleVoices();
        player = 0;
        if (gBattleState.viewportCount > 0) {
            do {
                playerViews[player].viewOffset = 0;
                playerViews[player].viewMode = state->participants[player].settings.savedViewMode;
                player++;
            } while (player < gBattleState.viewportCount);
        }
        initializeFrameBuffers(renderBuffers);
        resetHudMessageQueues();
        initializeWeaponTables();
        initializeNavigationBindings();
        spawnMapEntities();
        spawnInitialBattleRoster();
        if (state->linked != 0) {
            configureLinkWait(LINK_WAIT_VBLANK, 5);
            if (performLinkHandshake(state->playerCount, 0) == 0) {
                /* Draw "WAITING FOR / OTHER CONSOLE" on both display pages. */
                for (page = 0; page < 2; page++) {
                    SetDefDrawEnv(&drawEnv, page * 320, 0, 0x140, 0xF0);
                    PutDrawEnv(&drawEnv);
                    buffer = advanceFrameBuffers(renderBuffers);
                    for (packetIndex = 0; packetIndex < 3; packetIndex++) {
                        gpuLinkPacket(buffer->menu.orderingTable, &buffer->menu.menuTags[packetIndex]);
                    }
                    drawGameText(waitingForText, &menuTextFont.font, 160,
                                  120 - menuTextFont.font.lineHeight -
                                      menuTextFont.font.lineHeight / 2,
                                  (TextFrame *)buffer, buffer->menu.orderingTable,
                                  TEXT_COLOR | TEXT_CENTER_X | TEXT_SHADOW,
                                  activeMapSettings->textColor[0], activeMapSettings->textColor[1],
                                  activeMapSettings->textColor[2], 2, 2);
                    drawGameText(otherConsoleText, &menuTextFont.font, 160,
                                  120 + menuTextFont.font.lineHeight / 2,
                                  (TextFrame *)buffer, buffer->menu.orderingTable,
                                  TEXT_COLOR | TEXT_CENTER_X | TEXT_SHADOW,
                                  activeMapSettings->textColor[0], activeMapSettings->textColor[1],
                                  activeMapSettings->textColor[2], 2, 2);
                    drawControllerLegend(buffer, &legendQuit);
                    DrawOTag((u32 *)&buffer->menu.orderingTable[0x7FF]);
                    DrawSync(0);
                }
                while (performLinkHandshake(state->playerCount, 0) == 0 && state->exitReason == 0) {
                    pollControllerInputs(controllerInputSlots, 8);
                    if (controllerInputSlots[0].buttons & 0x10) {
                        if (state->options.inGameMenu != 0) {
                            state->exitReason = 1;
                        } else {
                            state->exitReason = 4;
                        }
                    }
                }
            }
            configureLinkWait(LINK_WAIT_COUNTER, &verticalBlankCount, 5);
        }
        pollControllerInputs(controllerInputSlots, 8);
        pollControllerInputs(controllerInputSlots, 8);
        pollControllerInputs(controllerInputSlots, 8);
        if (controllerInputSlots[gBattleState.viewportCount - 1].portAddress != -1) {
            for (player = 0; player < gBattleState.viewportCount; player++) {
                pausedControllerPorts[player] = controllerInputSlots[player].portAddress;
            }
        }
        if (state->battleMode != 0 || state->linked != 0) {
            resetControllerInputSlots();
        }
        inputIndex = 0;
        if (gBattleState.viewportCount > 0) {
            do {
                setPlayerRumbleEnabled(inputIndex, state->playbackMode == 3 &&
                                              state->participants[inputIndex].settings.vibrationEnabled != 0);
                inputIndex++;
            } while (inputIndex < gBattleState.viewportCount);
        }
        remoteRequest = 0;
        initializeFrameSyncCallbacks();
        battleFrameNumber = 0;
        renderFrame = 1;
        while (state->exitReason == 0) {
            if (renderFrame != 0) {
                frameBuffer = advanceFrameBuffers(renderBuffers);
            }
            pollControllerInputs(controllerInputSlots, 4);
#ifdef TM3_OPM17
            if ((controllerInputSlots[0].buttons & 0x100) || controllerInputSlots[0].idleFrames >= 1800U)
                goto leaveDemo;
#endif
            if (state->battleMode == 0) {
                if (state->playbackMode == 1 || state->playbackMode == 2) {
                    requestPressed = controllerInputSlots[0].buttons & 0x800;
#ifdef TM3_OPM17
                    if (requestPressed != 0) {
#else
                    if (requestPressed != 0 ||
                        (state->playbackMode == 1 && controllerInputSlots[0].idleFrames >= 1800U)) {
#endif
                        if (state->options.inGameMenu != 0) {
#ifdef TM3_OPM17
                            state->battleMode = 1;
#else
                            if (requestPressed != 0) {
                                state->battleMode = 1;
                            } else {
                                state->exitReason = 1;
                            }
#endif
                        } else {
                            state->exitReason = 4;
                        }
                        controllerInputSlots[0].idleFrames = 0;
                        controllerInputSlots[0].buttons &= ~0x800;
                    }
                } else {
                    player = 0;
                    if (gBattleState.viewportCount > 0) {
                        do {
                            if (((controllerInputSlots[player].buttons & 0x800) ||
                                 pausedControllerPorts[player] != controllerInputSlots[player].portAddress ||
                                 (u32)controllerInputSlots[player].disconnectedFrames >= 10) &&
                                state->playbackMode == 3) {
                                state->requestingPlayer = player + 1;
                                break;
                            }
                            player++;
                        } while (player < gBattleState.viewportCount);
                    }
                }
            }
            if (state->linked != 0 && state->playbackMode == 3) {
                localFrame = getBattleFrameNumber();
                localRandomState = getGameRandomState();
                while (!transferLinkBlock(&gBattleState.requestingPlayer, 4, &remoteRequest, 4) ||
                       state->requestingPlayer != 0 || remoteRequest != 0 ||
                       !transferLinkBlock(controllerInputSlots, gBattleState.viewportCount * sizeof(InputSlot),
                                      &controllerInputSlots[gBattleState.viewportCount],
                                      state->linked * sizeof(InputSlot)) ||
                       !transferLinkBlock(&localFrame, sizeof(localFrame), &remoteFrame, sizeof(remoteFrame)) ||
                       !transferLinkBlock(&localRandomState, sizeof(localRandomState),
                                      &remoteRandomState, sizeof(remoteRandomState))) {
                    if (state->exitReason != 0) {
                        break;
                    }
                    if (runBattlePauseMenu(&frameBuffer, remoteRequest) == 5) {
                        if (state->options.inGameMenu != 0) {
                            state->exitReason = 1;
                        } else {
                            state->exitReason = 4;
                        }
                    }
                }
                if (state->exitReason == 0) {
                    if (remoteFrame != localFrame) {
                        scheduleLinkErrorExit(1);
                    } else if (remoteRandomState != localRandomState) {
                        scheduleLinkErrorExit(2);
                    }
                }
            } else if (state->requestingPlayer != 0 && runBattlePauseMenu(&frameBuffer, 0) == 5) {
                if (state->options.inGameMenu != 0) {
                    state->exitReason = 1;
                } else {
                    state->exitReason = 4;
                }
            }
            player = 0;
            stepEntityListsAndCollisions();
            /* The view, sound and texture updates run on the scratchpad stack. */
            SWITCH_TO_SCRATCHPAD_STACK(savedStackPointer);
            if (gBattleState.viewportCount > 0) {
                do {
                    updatePlayerCamera(&playerViews[player], &controllerInputSlots[player]);
                    player++;
                } while (player < gBattleState.viewportCount);
            }
            updateSoundVoices();
            uploadNextTextureFrame();
            updateHudMessageTimers();
            RESTORE_SAVED_STACK(savedStackPointer);
            if (renderFrame == 0) {
                VSync(0);
            } else {
                drawActivePlayerViews();
                presentAndSyncFrame();
            }
            if (state->battleMode != 0) {
                updateFrontEndMenu();
            } else {
                for (player = 0; player < gBattleState.viewportCount; player++) {
                    if (controllerInputSlots[player].buttons & 0x100) {
                        playerViews[player].viewMode++;
                        if (playerViews[player].viewMode > CAMERA_FAR) {
                            playerViews[player].viewMode = CAMERA_IN_CAR;
                        }
                        playerViews[player].viewChanged = 1;
                    } else {
                        playerViews[player].viewChanged = 0;
                    }
                    state->participants[player].settings.savedViewMode = playerViews[player].viewMode;
                }
                if (gBattleState.playbackMode == 1 || gBattleState.playbackMode == 2) {
                    /* Spectator cameras: cycle targets, nudge the view and step frames. */
                    toggleFrame = 0;
                    for (player = 0; player < gBattleState.viewportCount; player++) {
                        if (playerViews[player].selectedEntity == 0) {
                            if (controllerInputSlots[player].buttons & 0xC) {
                                playerViews[player].selectedEntity = gBattleState.vehicles[0];
                                playerViews[player].viewChanged = 1;
                            }
                        } else {
                            for (entityIndex = 0; entityIndex < gBattleState.vehicleCount; entityIndex++) {
                                if (playerViews[player].selectedEntity == gBattleState.vehicles[entityIndex]) {
                                    break;
                                }
                            }
                            if (controllerInputSlots[player].buttons & 4) {
                                if (--entityIndex < 0) {
                                    entityIndex = gBattleState.vehicleCount - 1;
                                }
                            }
                            if (controllerInputSlots[player].buttons & 8) {
                                if (++entityIndex >= gBattleState.vehicleCount) {
                                    entityIndex = 0;
                                }
                            }
                            if (playerViews[player].selectedEntity != gBattleState.vehicles[entityIndex]) {
                                playerViews[player].selectedEntity = gBattleState.vehicles[entityIndex];
                                playerViews[player].viewChanged = 1;
                            }
                        }
                        if (controllerInputSlots[player].inputFlags & 2) {
                            playerViews[player].viewOffset -= 0x10;
                        }
                        if (controllerInputSlots[player].inputFlags & 1) {
                            playerViews[player].viewOffset += 0x10;
                        }
                        if (controllerInputSlots[player].inputFlags & 0x8000) {
                            VSync(0);
                            VSync(0);
                            VSync(0);
                        }
                        if (controllerInputSlots[player].inputFlags & 0x2000) {
                            toggleFrame = 1;
                        }
                        if (controllerInputSlots[player].inputFlags & 0x4000) {
                            stopAllSampleVoices();
                            do {
                                VSync(0);
                                pollControllerInputs(controllerInputSlots, 8);
                                VSync(0);
                            } while (controllerInputSlots[player].inputFlags & 0x4000);
                        }
                    }
                    if (toggleFrame && renderFrame) {
                        renderFrame = 0;
                    } else {
                        renderFrame = 1;
                    }
                }
            }
            updateBattleRoundOutcome();
#ifdef TM3_OPM17
            if (state->exitReason == 4)
                goto leaveDemo;
#endif
            battleFrameNumber++;
        }
        stopAllSampleVoices();
        roundExitNoop();
    }
#ifdef TM3_OPM17
leaveDemo:
    stopAllSampleVoices();
    clearFrameSyncCallbacks();
    resetControllerMotors();
    loadMenuImage(74, 0);
    waitDemoDisplay(12);
    loadMenuImage(75, 0);
    waitDemoDisplay(4);
    loadMenuImage(6, 0);
    CdSync(0, 0);
    CdFlush();
    SpuQuit();
    stopControllerCommunication();
    ResetGraph(3);
    StopCallback();
#endif
}
