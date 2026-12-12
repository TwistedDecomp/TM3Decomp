#include "psyq_memory.h"
#include "frame_sync.h"
#include "cd_playlist.h"
#include "spu_voice.h"
#include "font_data.h"
#include "vblank.h"
#include "menu_battle_settings.h"
#include "controller_lookup.h"
#include "controller_output.h"
#include "draw_sync.h"
#include "input_slot.h"
#include "link_state.h"
#include "pause_menu.h"
#include "player_view.h"
#include "text_render.h"
#include "viewport_layout.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct {
    u8 red, green, blue, code;
    s16 x, y;
} ByteColorVertex;

typedef struct {
    GpuTag tag;
    ByteColorVertex vertex[4];
} ByteColorQuad;

typedef struct {
    DrawPacket draw;
    HudSprite sprite;
    DrawModePacket mode;
    ByteColorQuad background[2];
    RadarTile edges[3];
    ByteColorQuad foreground[2];
} OverlayPackets;

typedef struct {
    s32 index;
    DisplayEnv display;
    DrawPacket drawPacket;
    GpuTag orderingTable[0x800];
    u8 pad2058[0x20AA8 - 0x2058];
    OverlayPackets overlay;
} PauseFrame;

extern const char *pauseOptionLabels[];
extern const char *cameraDistanceLabels[];
extern const char *pauseConfirmChoices[2];
extern s8 linkedPauseResults[][5];
extern s8 pausedControllerPorts[4];
extern u16 viewportWidth;
extern u16 viewportHeight;
extern const char otherConsolePausedText[];
extern char pauseConfirmText[];
extern char pauseMissingControllerText[];
extern char pauseOptionAdjustGlyph[];
extern char pauseProfileOneGlyph[];
extern char pauseDefaultProfileGlyph[];

extern void drawActivePlayerViews(void);
extern s32 rsin(s32 angle);
extern void generateCampaignPassword(s32, s32, s32, u16 *);

s32 runPauseMenu(RenderBuffer **frameBuffer, s32 player, s32 remoteRequest) {
    InputSlot savedSlots[8];
    u16 passwordButtons[16];
    char passwordText[16];
    s8 sendByte;
    s8 recvByte;
    s32 pulseAngle;
    s32 pulseScale;
    s32 selection;
    s32 page;
    s32 menuResult;
    s32 confirmNo;
    s32 textX;
    s32 menuX;
    s32 menuY;
    s32 previousSelection;
    InputSlot *controller;
    PauseFrame *frame;
    s32 i;
    s32 menuWidth;
    s32 menuHeight;
    s32 y;

    pulseAngle = 0;
    selection = 0;
    page = 0;
    confirmNo = 0;
    previousSelection = 0;
    frame = (PauseFrame *)*frameBuffer;
    for (i = 0; i < 8; i++) {
        savedSlots[i] = controllerInputSlots[i];
    }
    resetControllerMotors();
    stopAllSampleVoices();
    pauseCdAudio();
    menuResult = -1;
    if (remoteRequest != 0) {
        menuResult = -2;
    }
    while (menuResult == -1 || menuResult == -2) {
        drawActivePlayerViews();
        DrawSync(0);
        VSync(2);
        drawSyncComplete = 1;
        elapsedVerticalBlanks = 2;
        presentAndSyncFrame();
        frame = (PauseFrame *)advanceFrameBuffers(renderBuffers);
        menuWidth = frame->overlay.sprite.width;
        menuHeight = frame->overlay.sprite.height + 4 +
            ((!gBattleState.eliminationMode &&
              (gBattleState.level != 0 || gBattleState.nextLevel != 0) &&
              gBattleState.playerCount + gBattleState.additionalPlayers < 2) *
             (controllerIconFont.height + 4)) +
            (viewportLayoutTables[gBattleState.viewportCount - 1]->count == 1 ? 57 : 68);
        menuX = (viewportWidth - menuWidth) / 2;
        menuX += viewportLayoutTables[gBattleState.viewportCount - 1]->layouts[gBattleState.layoutIndex[gBattleState.viewportCount - 1]].placements[player].x;
        if (menuX < 8) {
            menuX = 8;
        }
        if (menuX > 312 - menuWidth) {
            menuX = 312 - menuWidth;
        }
        menuY = (viewportHeight - menuHeight) / 2;
        menuY += viewportLayoutTables[gBattleState.viewportCount - 1]->layouts[gBattleState.layoutIndex[gBattleState.viewportCount - 1]].placements[player].y;
        if (menuY < 8) {
            menuY = 8;
        }
        if (menuY > 232 - menuHeight) {
            menuY = 232 - menuHeight;
        }
        pollControllerInputs(controllerInputSlots, 8);
        if (controllerInputSlots[gBattleState.viewportCount - 1].portAddress != -1) {
            for (i = 0; i < gBattleState.viewportCount; i++) {
            }
        }
        if (pausedControllerPorts[player] == controllerInputSlots[player].portAddress) {
            controller = &controllerInputSlots[player];
        } else {
            controller = NULL;
            for (i = 0; i < player; i++) {
                if (pausedControllerPorts[player] == controllerInputSlots[i].portAddress) {
                    controller = &controllerInputSlots[i];
                }
            }
        }
        if (menuResult == -2) {
            drawGameText(otherConsolePausedText, &menuTextFont.font, 160, 120, (TextFrame *)frame, &frame->orderingTable[0], 0x14, 3, 2);
            for (i = 0; i < gBattleState.viewportCount; i++) {
                if ((controllerInputSlots[i].buttons & 0x800) ||
                    pausedControllerPorts[i] != controllerInputSlots[i].portAddress ||
                    (u32)controllerInputSlots[i].disconnectedFrames >= 10) {
                    player = i;
                    menuResult = -1;
                    break;
                }
            }
        } else {
            if (gBattleState.battleMode == 2) {
                pulseAngle += 0x199;
            } else {
                pulseAngle += 0x111;
            }
            pulseScale = rsin(pulseAngle) / 2 + 0x1000;
            textX = menuX + 20;
            y = menuY + frame->overlay.sprite.height + 4;
            switch (page) {
            case 0:
                if (controller != NULL) {
                    if (controller->buttons & 0x40) {
                        if (selection != 3 && selection != 4) {
                            startSampleAtDefaultPitch(0x11, 0, 0x3FFF, 0x3FFF);
                        }
                        switch (selection) {
                        case 0:
                            menuResult = 0;
                            break;
                        case 1:
                            page = 1;
                            break;
                        case 5:
                            page = 2;
                            confirmNo = 1;
                            break;
                        }
                    } else {
                        s32 dir = 0;
                        if (controller->buttons & 0x4000) {
                            dir = 1;
                        } else if (controller->buttons & 0x1000) {
                            dir = -1;
                        }
                        do {
                            selection += dir;
                            if (selection < 0) {
                                selection = 5;
                            } else if (selection >= 6) {
                                selection = 0;
                            }
                        } while (selection == 2 && viewportLayoutTables[gBattleState.viewportCount - 1]->count == 1);
                    }
                    if (selection == 2) {
                        s32 dir = 0;
                        if (controller->buttons & 0x8000) {
                            dir = -1;
                        } else if (controller->buttons & 0x2000) {
                            dir = 1;
                        }
                        if (dir != 0) {
                            gBattleState.layoutIndex[gBattleState.viewportCount - 1] += dir;
                            if (gBattleState.layoutIndex[gBattleState.viewportCount - 1] > viewportLayoutTables[gBattleState.viewportCount - 1]->count - 1) {
                                gBattleState.layoutIndex[gBattleState.viewportCount - 1] = 0;
                            } else if (gBattleState.layoutIndex[gBattleState.viewportCount - 1] < 0) {
                                gBattleState.layoutIndex[gBattleState.viewportCount - 1] = viewportLayoutTables[gBattleState.viewportCount - 1]->count - 1;
                            }
                            menuBattleSettings.layoutIndex[gBattleState.viewportCount - 1] = gBattleState.layoutIndex[gBattleState.viewportCount - 1];
                            DrawSync(0);
                            configureViewportBuffers(renderBuffers);
                            initializeHudFrame(&renderBuffers[0].hud);
                            initializeHudFrame(&renderBuffers[1].hud);
                        }
                    }
                    if (selection == 3) {
                        if (controller->inputFlags & 0x2000) {
                            if (gBattleState.options.soundVolume < 16) {
                                gBattleState.options.soundVolume++;
                            }
                        }
                        if (controller->inputFlags & 0x8000) {
                            if (gBattleState.options.soundVolume > 0) {
                                gBattleState.options.soundVolume--;
                            }
                        }
                    }
                    if (selection == 4) {
                        if (controller->inputFlags & 0x2000) {
                            if (gBattleState.options.cdVolume < 16) {
                                gBattleState.options.cdVolume++;
                            }
                        }
                        if (controller->inputFlags & 0x8000) {
                            if (gBattleState.options.cdVolume > 0) {
                                gBattleState.options.cdVolume--;
                            }
                        }
                        if (previousSelection != 4) {
                            resumeCdAudio();
                        }
                        setCdMixVolume(gBattleState.options.cdVolume);
                    } else {
                        pauseCdAudio();
                    }
                    setSampleVolumeScale(gBattleState.options.soundVolume);
                    if (selection == 3) {
                        if (previousSelection != selection) {
                            startSampleAtDefaultPitch(2, 0, 0x13FF, 0x13FF);
                        } else {
                            setSampleVoiceVolume(0, 0x13FF, 0x13FF);
                        }
                    } else if (previousSelection != selection) {
                        startSampleAtDefaultPitch(0x12, 0, 0x3FFF, 0x3FFF);
                    }
                    if (previousSelection == 3 && selection != previousSelection) {
                        stopSampleVoice(0);
                    }
                }
                frame->overlay.background[1].vertex[2].y =
                    frame->overlay.background[1].vertex[3].y = menuY + menuHeight;
                previousSelection = selection;
                if (!gBattleState.eliminationMode &&
                    (gBattleState.level != 0 || gBattleState.nextLevel != 0) &&
                    gBattleState.playerCount + gBattleState.additionalPlayers < 2 &&
                    controller != NULL) {
                    s32 level = gBattleState.level;
                    if (gBattleState.nextLevel != 0) {
                        level++;
                    }
                    generateCampaignPassword(gBattleState.difficulty, level,
                                  gBattleState.characters[0], passwordButtons);
                    passwordText[0] = '\0';
                    for (i = 0; passwordButtons[i] != 0; i++) {
                        const char *label = getControllerButtonLabel(passwordButtons[i], controller->bindingProfile);
                        if (label != NULL) {
                            PsyqStrcat((s8 *)passwordText, (const s8 *)label);
                        }
                    }
                    drawGameText(passwordText, &controllerIconFont, menuX + menuWidth / 2 + 1, y,
                                  (TextFrame *)frame, &frame->orderingTable[0], TEXT_CENTER_X);
                    y += controllerIconFont.height + 4;
                }
                for (i = 0; i < 6; i++) {
                    if (i == 2 && viewportLayoutTables[gBattleState.viewportCount - 1]->count == 1) {
                        continue;
                    }
                    if (i != selection) {
                        drawGameText(pauseOptionLabels[i], &menuTextFont.font, textX, y,
                                      (TextFrame *)frame, &frame->orderingTable[0], 0);
                        if (i == 3) {
                            addPrim(&frame->orderingTable[0], &frame->overlay.foreground[0]);
                        }
                        if (i == 4) {
                            addPrim(&frame->orderingTable[0], &frame->overlay.foreground[1]);
                        }
                    } else {
                        if (i == 3) {
                            addPrim(&frame->orderingTable[0], &frame->overlay.foreground[0]);
                        }
                        if (i == 4) {
                            addPrim(&frame->orderingTable[0], &frame->overlay.foreground[1]);
                        }
                        frame->overlay.background[0].vertex[2].y =
                            frame->overlay.background[0].vertex[3].y =
                            frame->overlay.background[1].vertex[0].y =
                            frame->overlay.background[1].vertex[1].y = y + (menuTextFont.font.lineHeight >> 1);
                        {
                            s32 shade = (pulseScale * 170) >> 12;
                            drawGameText(pauseOptionLabels[i], &menuTextFont.font, textX, y,
                                          (TextFrame *)frame, &frame->orderingTable[0],
                                          0x12, shade, shade, shade, 1, 1);
                        }
                        drawGameText(pauseOptionLabels[i], &menuTextFont.font, textX - 1, y - 1,
                                      (TextFrame *)frame, &frame->orderingTable[0],
                                      2, 0, 0, 0);
                    }
                    if (i == 3) {
                        frame->overlay.foreground[0].vertex[0].y = y + 2;
                    }
                    if (i == 4) {
                        frame->overlay.foreground[1].vertex[0].y = y + 2;
                    }
                    y += 11;
                }
                for (i = 0; i < 2; i++) {
                    s32 vol;
                    s32 offset;
                    frame->overlay.foreground[i].vertex[2].x = textX;
                    frame->overlay.foreground[i].vertex[0].x = textX;
                    frame->overlay.foreground[i].vertex[1].x = textX;
                    if (i == 0) {
                        vol = gBattleState.options.soundVolume;
                    } else {
                        vol = gBattleState.options.cdVolume;
                    }
                    offset = frame->overlay.foreground[i].vertex[0].x - menuX + 8;
                    frame->overlay.foreground[i].vertex[1].x += ((menuWidth - offset) * vol) / 16;
                    frame->overlay.foreground[i].vertex[3].x = frame->overlay.foreground[i].vertex[1].x;
                    frame->overlay.foreground[i].vertex[1].y = frame->overlay.foreground[i].vertex[0].y;
                    frame->overlay.foreground[i].vertex[2].y =
                        frame->overlay.foreground[i].vertex[3].y = frame->overlay.foreground[i].vertex[0].y + 4;
                }
                break;
            case 1:
                if (controller != NULL) {
                    if (controller->buttons & 0x40) {
                        startSampleAtDefaultPitch(0x11, 0, 0x3FFF, 0x3FFF);
                        page = 0;
                    }
                    if (controller->buttons & 0x4000) {
                        startSampleAtDefaultPitch(0x12, 0, 0x3FFF, 0x3FFF);
                        playerViews[player].viewMode++;
                        if (playerViews[player].viewMode > CAMERA_FAR) {
                            playerViews[player].viewMode = CAMERA_IN_CAR;
                        }
                    }
                    if (controller->buttons & 0x1000) {
                        startSampleAtDefaultPitch(0x12, 0, 0x3FFF, 0x3FFF);
                        playerViews[player].viewMode--;
                        if (playerViews[player].viewMode > CAMERA_FAR) {
                            playerViews[player].viewMode = CAMERA_FAR;
                        }
                    }
                    gBattleState.participants[player].settings.savedViewMode = playerViews[player].viewMode;
                }
                playerViews[player].viewChanged = 1;
                updatePlayerCamera(&playerViews[player], &controllerInputSlots[player]);
                frame->overlay.background[1].vertex[2].y =
                    frame->overlay.background[1].vertex[3].y = menuY + frame->overlay.sprite.height + 50;
                for (i = 0; i < 4; i++) {
                    if (i != playerViews[player].viewMode) {
                        drawGameText(cameraDistanceLabels[i], &menuTextFont.font, textX, y,
                                      (TextFrame *)frame, &frame->orderingTable[0], 0);
                    } else {
                        frame->overlay.background[0].vertex[2].y =
                            frame->overlay.background[0].vertex[3].y =
                            frame->overlay.background[1].vertex[0].y =
                            frame->overlay.background[1].vertex[1].y = y + (menuTextFont.font.lineHeight >> 1);
                        {
                            s32 shade = (pulseScale * 170) >> 12;
                            drawGameText(cameraDistanceLabels[i], &menuTextFont.font, textX, y,
                                          (TextFrame *)frame, &frame->orderingTable[0],
                                          0x12, shade, shade, shade, 1, 1);
                        }
                        drawGameText(cameraDistanceLabels[i], &menuTextFont.font, textX - 1, y - 1,
                                      (TextFrame *)frame, &frame->orderingTable[0],
                                      2, 0, 0, 0);
                    }
                    y += 11;
                }
                break;
            case 2:
                if (controller != NULL) {
                    if (controller->buttons & 0x40) {
                        startSampleAtDefaultPitch(0x11, 0, 0x3FFF, 0x3FFF);
                        if (confirmNo == 0) {
                            menuResult = selection;
                        } else {
                            page = 0;
                        }
                    } else if (controller->buttons & 0x5000) {
                        startSampleAtDefaultPitch(0x12, 0, 0x3FFF, 0x3FFF);
                        confirmNo ^= 1;
                    }
                }
                frame->overlay.background[1].vertex[2].y =
                    frame->overlay.background[1].vertex[3].y = menuY + frame->overlay.sprite.height + 61;
                drawGameText(pauseConfirmText, &menuTextFont.font, menuX + frame->overlay.sprite.width / 2, y,
                              (TextFrame *)frame, &frame->orderingTable[0], 0x16, 0x60, 0x60, 0x80, 1, 1);
                y += 11;
                drawGameText(pauseOptionLabels[selection], &menuTextFont.font, menuX + frame->overlay.sprite.width / 2, y,
                              (TextFrame *)frame, &frame->orderingTable[0], 0x16, 0x60, 0x60, 0x80, 1, 1);
                y += 22;
                for (i = 0; i < 2; i++) {
                    if (i != confirmNo) {
                        drawGameText(pauseConfirmChoices[i], &menuTextFont.font, textX, y,
                                      (TextFrame *)frame, &frame->orderingTable[0], 0);
                    } else {
                        frame->overlay.background[0].vertex[2].y =
                            frame->overlay.background[0].vertex[3].y =
                            frame->overlay.background[1].vertex[0].y =
                            frame->overlay.background[1].vertex[1].y = y + (menuTextFont.font.lineHeight >> 1);
                        {
                            s32 shade = (pulseScale * 170) >> 12;
                            drawGameText(pauseConfirmChoices[i], &menuTextFont.font, textX, y,
                                          (TextFrame *)frame, &frame->orderingTable[0],
                                          0x12, shade, shade, shade, 1, 1);
                        }
                        drawGameText(pauseConfirmChoices[i], &menuTextFont.font, textX - 1, y - 1,
                                      (TextFrame *)frame, &frame->orderingTable[0],
                                      2, 0, 0, 0);
                    }
                    y += 11;
                }
                break;
            }
            frame->overlay.sprite.x = menuX;
            frame->overlay.sprite.y = menuY;
            addPrim(&frame->orderingTable[0], &frame->overlay.sprite);
            addPrim(&frame->orderingTable[0], &frame->overlay.mode);
            if (controller == NULL) {
                drawGameText(pauseMissingControllerText, &menuTextFont.font, menuX + 5,
                              frame->overlay.background[0].vertex[2].y - (menuTextFont.font.lineHeight >> 1),
                              (TextFrame *)frame, &frame->orderingTable[0], 0x12, 0xFF, 0xFF, 0, 1, 1);
            } else {
                const char *icon;
                if (page == 0 && (selection == 2 || selection == 3 || selection == 4)) {
                    icon = pauseOptionAdjustGlyph;
                } else if (controller->bindingProfile == 1) {
                    icon = pauseProfileOneGlyph;
                } else {
                    icon = pauseDefaultProfileGlyph;
                }
                drawGameText(icon, &controllerIconFont, menuX + 2,
                              frame->overlay.background[0].vertex[2].y - (controllerIconFont.height >> 1),
                              (TextFrame *)frame, &frame->orderingTable[0], 0);
            }
            frame->overlay.background[0].vertex[0].x =
                frame->overlay.background[0].vertex[2].x =
                frame->overlay.background[1].vertex[0].x =
                frame->overlay.background[1].vertex[2].x = menuX + 1;
            frame->overlay.background[0].vertex[1].x =
                frame->overlay.background[0].vertex[3].x =
                frame->overlay.background[1].vertex[1].x =
                frame->overlay.background[1].vertex[3].x = menuX + frame->overlay.sprite.width - 1;
            frame->overlay.background[0].vertex[0].y =
                frame->overlay.background[0].vertex[1].y = frame->overlay.sprite.y + frame->overlay.sprite.height;
            addPrim(&frame->orderingTable[0], &frame->overlay.background[0]);
            addPrim(&frame->orderingTable[0], &frame->overlay.background[1]);
            {
                s16 edgeHeight;
                frame->overlay.edges[0].x = menuX;
                frame->overlay.edges[0].y = frame->overlay.sprite.y + frame->overlay.sprite.height;
                frame->overlay.edges[1].x = menuX + frame->overlay.sprite.width - 1;
                edgeHeight = frame->overlay.background[1].vertex[2].y - frame->overlay.background[0].vertex[0].y + 1;
                frame->overlay.edges[0].height = edgeHeight;
                frame->overlay.edges[1].y = frame->overlay.edges[0].y;
                frame->overlay.edges[1].height = edgeHeight;
            }
            frame->overlay.edges[2].x = menuX + 1;
            frame->overlay.edges[2].y = frame->overlay.background[1].vertex[2].y;
            for (i = 0; i < 3; i++) {
                addPrim(&frame->orderingTable[0], &frame->overlay.edges[i]);
            }
        }
        addPrim(&frame->orderingTable[0], &((PauseFrame *)getActiveDisplayFrame())->overlay.draw);
        if (gBattleState.linked && gBattleState.playbackMode == 3) {
            sendByte = menuResult;
            if (!transferLinkBlock(&sendByte, 1, &recvByte, 1)) {
                if (menuResult != 5) {
                    menuResult = -1;
                }
            } else {
                switch (sendByte) {
                case -2: sendByte = 0; break;
                case -1: sendByte = 1; break;
                case 0:  sendByte = 2; break;
                case 5:  sendByte = 3; break;
                }
                switch (recvByte) {
                case -2: recvByte = 0; break;
                case -1: recvByte = 1; break;
                case 0:  recvByte = 2; break;
                case 5:  recvByte = 3; break;
                }
                menuResult = linkedPauseResults[sendByte][recvByte];
            }
        }
    }
    *frameBuffer = (RenderBuffer *)frame;
    stopAllSampleVoices();
    resumeCdAudio();
    pollControllerInputs(controllerInputSlots, 8);
    if (controllerInputSlots[gBattleState.viewportCount - 1].portAddress != -1) {
        for (i = 0; i < gBattleState.viewportCount; i++) {
            pausedControllerPorts[i] = controllerInputSlots[i].portAddress;
        }
        for (i = 0; i < 8; i++) {
            controllerInputSlots[i] = savedSlots[i];
        }
        for (i = 0; i < gBattleState.viewportCount; i++) {
            controllerInputSlots[i].portAddress = pausedControllerPorts[i];
        }
    } else {
        for (i = 0; i < 8; i++) {
            controllerInputSlots[i] = savedSlots[i];
        }
    }
    {
        s32 j;
        for (j = 0; j < gBattleState.viewportCount; j++) {
            setPlayerRumbleEnabled(j, gBattleState.playbackMode == 3 && gBattleState.participants[j].settings.vibrationEnabled != 0);
        }
    }
    return menuResult;
}
