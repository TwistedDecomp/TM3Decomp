#include "field_offset.h"
#include "game_random.h"
#include "spu_voice.h"
#include "font_data.h"
#include "vblank.h"
#include "tracked_sound.h"
#include "front_end_menus.h"
#include "vehicle_weapons.h"
#include "controller_lookup.h"
#include "menu_primitives.h"
#include "card_state.h"
#include "cheat_codes.h"
#include "entity_spawn.h"
#include "text_render.h"
#include "input_slot.h"
#include "menu_battle_settings.h"
#include "battle_random.h"
#include "link_state.h"
#include "card_title.h"
#include "cd_playlist.h"
#include "controller_legend.h"
#include "menu_label_draw.h"
#include "map_settings.h"
#include "tim_image.h"
#include "draw_sync.h"
#include "gpu_image.h"
#include "player_view.h"
#include "textured_quad.h"

Menu *activeFrontEndMenu = &mainMenu.header;
s32 menuBackEnabled = 1;
s32 menuPlayerIndex = 0;
s32 menuOpponentIndex = 0;
s32 uploadedPreviewCharacter = -1;
s32 cardMenuTransferActive = 0;
s32 cachedCardTitleGlyphCount = 0;
s32 frontEndEntryPending = 1;
s32 previewLightsNeedInit = 1;
s32 participantPreviewLayoutActive = 0;
Menu *previousFrontEndMenu = 0;
u32 menuLabelPulseAngle = 0;
u32 optionsPanelPulseAngle = 0;
s32 bindingCaptureActive = 0;
extern void updateOpponentVehicleChoice(void);
extern void skipUnavailableMenuVehicle(s32 slot, s32 player);
extern void drawCharacterPreview(u8 *buffer, s32 labelEndX, s32 rowY, s32 player);

extern const char *menuToggleChoices[];

s32 adjustMenuChoice(s32 value, s32 minimum, s32 maximum, s32 wrap) {
    if ((controllerInputSlots[menuPlayerIndex].buttons & 0x2000) && (wrap || value < maximum)) {
        ++value;
        spawnEntity(ENTITY_TRACKED_SOUND, 0x12, 0);
    }
    if (value > maximum)
        value = minimum;
    if ((controllerInputSlots[menuPlayerIndex].buttons & 0x8000) && (wrap || minimum < value)) {
        --value;
        spawnEntity(ENTITY_TRACKED_SOUND, 0x12, 0);
    }
    if (value < minimum)
        value = maximum;
    return value;
}

void updateVibrationChoice(void) {
    BattleState *menu = &menuBattleSettings;
    s32 selection = adjustMenuChoice(menu->participants[menuPlayerIndex].settings.vibrationEnabled, 0, 1, 1);
    menu->participants[menuPlayerIndex].settings.vibrationEnabled = selection;
}

void drawVibrationChoice(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    BattleState *menu = &menuBattleSettings;
    drawMenuOptions(renderBuffer, rowY, drawVibrationChoice, 2, menuToggleChoices,
                  menu->participants[menuPlayerIndex].settings.vibrationEnabled, 3, 0);
}

void updateAbbreviatedDisplayChoice(void) {
    BattleState *menu = &menuBattleSettings;
    s32 selection = adjustMenuChoice(menu->participants[menuPlayerIndex].settings.abbreviatedDisplay, 0, 1, 1);
    menu->participants[menuPlayerIndex].settings.abbreviatedDisplay = selection;
}

void drawAbbreviatedDisplayChoice(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    BattleState *menu = &menuBattleSettings;
    drawMenuOptions(renderBuffer, rowY, drawAbbreviatedDisplayChoice, 2, menuToggleChoices,
                  menu->participants[menuPlayerIndex].settings.abbreviatedDisplay, 3, 0);
}

void updatePlayerVehicleChoice(void) {
    BattleState *menu = &menuBattleSettings;
    s32 idx;
    s32 r;
    if (menu->eliminationMode == 0) {
        if (menu->resumeFromPassword != 0) {
            return;
        }
    }
    r = adjustMenuChoice(menu->characters[menuPlayerIndex], 0, 0xF, 1);
    idx = menuPlayerIndex;
    menu->characters[idx] = r;
    skipUnavailableMenuVehicle(idx, idx);
}

void drawPlayerVehicleChoice(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    drawCharacterPreview(renderBuffer, labelEndX, rowY, menuPlayerIndex);
}

void updateAllyVehicleChoice(void) {
    BattleState *menu = &menuBattleSettings;

    updateOpponentVehicleChoice();
    skipUnavailableMenuVehicle(menuPlayerIndex, menu->viewportCount + menu->linked + menuOpponentIndex);
}

void drawOpponentVehicleChoice(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    BattleState *menu = &menuBattleSettings;

    drawCharacterPreview(renderBuffer, labelEndX, rowY, menu->viewportCount + menu->linked + menuOpponentIndex);
}

void setMenuBackEnabled(s32 value) {
    menuBackEnabled = value;
}

extern const char menuMemoryCardInMemoryText[], menuCardSlot1IsUnformattedText[];

void drawUnformattedCardWarning(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    GpuTag *primitives = &((MenuFrame *)renderBuffer)->menuTags[1];
    GameFont *font = &menuTextFont.font;
    s32 flags = 0x14;
    s32 one = 1;
    s32 menuTop, height, y, margin;

    menuTop = activeFrontEndMenu->top;
    height = font->lineHeight;
    margin = height + 24;
    y = menuTop - margin;
    y -= (u32)height >> one;
    y -= height;
    drawGameText(menuMemoryCardInMemoryText, font, 160, y, (TextFrame *)renderBuffer, primitives, flags, one, one);
    {
        s32 lineHeight = font->lineHeight;
        drawGameText(menuCardSlot1IsUnformattedText, font, 160, y + (lineHeight + ((u32)lineHeight >> one)),
                      (TextFrame *)renderBuffer, primitives, flags, one, one);
    }
}

void pollJoinMenuHandshake(void) {
    activeFrontEndMenu->entries[0].target = 0;
    if (performLinkHandshake(LINK_JOIN_MENU, 1) == 1) {
        s32 index = menuPlayerIndex;
        u8 *base = (u8 *)controllerInputSlots;
        InputSlot *slot = (InputSlot *)(base + index * sizeof(InputSlot));
        activeFrontEndMenu->entries[0].target = &newGameMenu.header;
        slot->flagsA |= 0x40;
    }
}

void chooseNewGameTarget(void) {
    if (linkCableDetected()) {
        activeFrontEndMenu->entries[activeFrontEndMenu->selected].target = &linkedGameMenu.header;
    } else {
        activeFrontEndMenu->entries[activeFrontEndMenu->selected].target = &newGameMenu.header;
    }
}

void linkOpponentSubmenus(s32 index) {
    s32 i;
    menuOpponentIndex = index;
    for (i = 0; i < activeFrontEndMenu->count; i++) {
        Menu *target = activeFrontEndMenu->entries[i].target;
        if (target && target != &frontEndExitTarget) {
            target->parent = opponentMenus[index];
        }
    }
}

s32 selectedBindingAction;

void linkPlayerSubmenus(s32 player) {
    Menu *active = activeFrontEndMenu;
    s32 i;

    menuPlayerIndex = player;
    for (i = 0; i < active->count; i++) {
        Menu *target = active->entries[i].target;
        if (target && target != &frontEndExitTarget) {
            target->parent = playerVehicleMenus[player];
        }
        active = activeFrontEndMenu;
    }

    selectedBindingAction = 0;
    playerSettingsMenu.entries[0].target = playerSettingsMenu.header.parent;
}

extern void setMenuDisplayPosition(s32 x, s32 y);
extern void applyMenuSampleVolume(s32 volume);
extern void applyMenuCdVolume(s32 volume);
extern void previewMenuDithering(s32 value);
extern void updateSoundVolumeChoice(void);

void updateSettingsMenu(void) {
    s32 index = menuPlayerIndex;
    TrackedSound *object;

    if (controllerInputSlots[index].buttons & 0x10) {
        BattleState *saved = &gBattleState;
        BattleState *menu = &menuBattleSettings;

        saved->options.drawDither = menu->options.drawDither;
        menu->options = saved->options;
        setMenuDisplayPosition(menu->options.screenX, menu->options.screenY);
        applyMenuSampleVolume(menu->options.soundVolume);
        applyMenuCdVolume(menu->options.cdVolume);
        previewMenuDithering(menu->options.drawDither);
    } else {
        Menu *menu = activeFrontEndMenu;
        if (menu->entries[menu->selected].updateSelected == updateSoundVolumeChoice) {
            return;
        }
    }
    object = findTrackedSound(0, 2);
    if (object) {
        requestEntityRemoval(object);
    }
}

s32 isSelectedMenuDrawCallback(MenuDrawFunction *draw) {
    Menu *menu = activeFrontEndMenu;
    s32 selected = menu->selected;
    if (selected >= 0 && menu->entries[selected].draw == draw) {
        return 1;
    }
    return 0;
}

void acceptMenuSettings(void) {
    if (controllerInputSlots[menuPlayerIndex].flagsA & 0x40) {
        BattleState *menu = &menuBattleSettings;
        BattleState *saved = &gBattleState;
        menu->options.drawDither = saved->options.drawDither;
        saved->options = menu->options;
    }
}

void restorePlayerSettingsOnBack(void) {
    s32 index = menuPlayerIndex;
    if (controllerInputSlots[index].buttons & 0x10) {
        BattleState *current = &menuBattleSettings;
        BattleState *saved = &gBattleState;
        current->participants[index].settings = saved->participants[index].settings;
    }
}

void acceptPlayerSettings(void) {
    s32 index = menuPlayerIndex;
    if (controllerInputSlots[index].flagsA & 0x40) {
        BattleState *saved = &gBattleState;
        BattleState *current = &menuBattleSettings;
        saved->participants[index].settings = current->participants[index].settings;
    }
}

void updateOpponentVehicleChoice(void) {
    enum { characterWord = FIELD_OFFSET(BattleState, characters) / sizeof(s32) };
    s32 index = menuBattleSettings.viewportCount + menuBattleSettings.linked + menuOpponentIndex;
    /* PsyQ keeps the settings base plus the variable index in a register. */
    s32 *state = (s32 *)&menuBattleSettings + index;
    s32 choice = adjustMenuChoice(state[characterWord], 0, 15, 1);
    s32 direction;

    state[characterWord] = choice;
    if (controllerInputSlots[menuPlayerIndex].buttons & 0x8000) {
        direction = -1;
    } else {
        direction = 1;
    }
    if ((u32)(choice - 14) < 2) {
        s32 *selected = state;
        do {
            selected[characterWord] += direction;
            if ((u32)selected[characterWord] >= 16) {
                selected[characterWord] = 0;
            }
        } while ((u32)(selected[characterWord] - 14) < 2);
    }
}

/* card_menu.c supplies the initialized definition of this common word. */
s32 selectedCardSlot;

/* The initialized format poll counter is in the adjacent card data. */
s32 cardFormatPollCount;

void chooseCardSaveTarget(void) {
    s32 slot;

    menuPlayerIndex = 0;
    if (getCardFormatState() == CARD_UNFORMATTED) {
        saveSettingsPromptMenu.entries[0].target = &formatCardPromptMenu.header;
        return;
    }

    slot = findSettingsSaveSlot();
    if (slot == -1) {
        saveSettingsPromptMenu.entries[0].target = 0;
        return;
    }
    selectedCardSlot = slot;
    saveSettingsPromptMenu.entries[0].target = &savingSettingsMenu.header;
}

void updateCardFormatPrompt(void) {
    activeFrontEndMenu->entries[0].target = &formattingCardMenu.header;
    if (getCardFormatState() == CARD_UNFORMATTED) {
        cardFormatPollCount = 0;
        return;
    }
    if (++cardFormatPollCount >= 21) {
        activeFrontEndMenu->entries[0].target = &saveSettingsPromptMenu.header;
        controllerInputSlots[menuPlayerIndex].flagsA |= 0x40;
    }
}

static inline void openCardMenu(Menu *target) {
    activeFrontEndMenu->entries[0].target = target;
    controllerInputSlots[menuPlayerIndex].flagsA |= 0x40;
}

void updateCardSlotMenu(void) {
    u8 *name;
    InputSlot *slots;

    if (cardSlotTitle(0) == (u8 *)-1) {
        openCardMenu(&saveSettingsPromptMenu.header);
        return;
    }
    if (getCardFormatState() == CARD_UNFORMATTED) {
        openCardMenu(&formatCardPromptMenu.header);
        return;
    }
    slots = controllerInputSlots;
    if (slots[menuPlayerIndex].flagsA & 0x40) {
        name = cardSlotTitle(selectedCardSlot);
        if (name != (u8 *)-1) {
            if (name == 0)
                activeFrontEndMenu->entries[0].target = &savingSettingsMenu.header;
            else
                activeFrontEndMenu->entries[0].target = &overwriteSettingsMenu.header;
            return;
        }
        slots[menuPlayerIndex].flagsA &= ~0x40;
    }
    selectedCardSlot = moveMenuGridSelection(0, selectedCardSlot, 15, 5);
}

void flagUnavailableCardSlot(void) {
    u8 *name = cardSlotTitle(selectedCardSlot);

    if (name == 0 || name == (u8 *)-1) {
        s32 index = menuPlayerIndex;
        InputSlot *slots = controllerInputSlots;
        InputSlot *slot = &slots[index];
        slot->buttons |= 0x10;
        slot->inputFlags |= 0x10;
    }
}

static inline void finishCardMenu(Menu *target) {
    InputSlot *inputs = controllerInputSlots;
    s32 index = menuPlayerIndex;
    activeFrontEndMenu->entries[0].target = target;
    inputs[index].flagsA |= 0x40;
    cardMenuTransferActive = 0;
}

void updateCardSaveMenu(void) {
    s32 status;
    MenuEntry *entry = activeFrontEndMenu->entries;

    entry->target = 0;
    cardMenuTransferActive = 1;
    status = stepCardSave(selectedCardSlot);
    if (status == CARD_TRANSFER_ERROR) {
        finishCardMenu(&saveErrorMenu.header);
    } else if (status == CARD_TRANSFER_COMPLETE) {
        finishCardMenu(&savedSettingsMenu.header);
    }
}

void updateCardCheckMenu(void) {
    s32 status;
    MenuEntry *entry = activeFrontEndMenu->entries;

    entry->target = 0;
    cardMenuTransferActive = 1;
    status = stepCardFormat();
    if (status == CARD_TRANSFER_ERROR) {
        finishCardMenu(&formatErrorMenu.header);
    } else if (status == CARD_TRANSFER_COMPLETE) {
        finishCardMenu(&formattedCardMenu.header);
    }
}

extern const char *vehicleRosterNames[];

static inline void configurePreview(s32 character) {
    PlayerView *preview = &playerViews[0];
    struct BattleVehicle *selected = gBattleState.vehicles[character];
    preview->viewChanged = 1;
    preview->viewMode = CAMERA_HIGH_CHASE;
    preview->selectedEntity = selected;
}

void drawCharacterPreview(u8 *buffer, s32 labelEndX, s32 rowY, s32 slot) {
    BattleState *settings = &menuBattleSettings;
    s32 character = settings->characters[slot];
    VehicleArsenal *vehicle;
    u16 buttons;

    drawGameText(vehicleRosterNames[character], &menuTextFont.font, 300, rowY, (TextFrame *)buffer,
                  &((MenuFrame *)buffer)->menuTags[1], 0x18, 1, 1);
    if (gBattleState.battleMode != 2) {
        return;
    }

    buttons = controllerInputSlots[menuPlayerIndex].inputFlags;
    if (!(buttons & 0x800)) {
        playerViews[0].viewOffset += 25;
    } else if (buttons & 4) {
        playerViews[0].viewOffset += 25;
    } else if (buttons & 8) {
        playerViews[0].viewOffset -= 25;
    }

    configurePreview(character);
    vehicle = (VehicleArsenal *)gBattleState.vehicles[character];
    vehicle->controls.selectedWeapon = WEAPON_SLOT_SPECIAL;
    if (hasActiveDetonableWeapon(vehicle) == 0) {
        vehicle->controls.weaponFireRequested = 1;
    } else {
        vehicle->controls.weaponFireRequested = 0;
    }
}

extern s32 canChooseCpuAlly(void);
extern s32 canPoolTournamentLives(void);
extern s32 classifyParticipantMenu(void *target);

void updatePlayerMenuLinks(void) {
    s32 i, selected;

    menuPlayerIndex = 0;
    if (!canChooseCpuAlly())
        menuBattleSettings.additionalPlayers = 0;
    if (!canPoolTournamentLives())
        menuBattleSettings.sharedLives = 0;

    selected = 0;
    for (i = 0; i < playerVehicleMenus[0]->count; ++i) {
        if (classifyParticipantMenu(playerVehicleMenus[0]->entries[i].target) ||
            playerVehicleMenus[0]->entries[i].target == &frontEndExitTarget) {
            selected = i;
            break;
        }
    }
    for (i = 0; i < tournamentMenu.header.count; ++i) {
        if (classifyParticipantMenu(tournamentMenu.entries[i].target) ||
            tournamentMenu.entries[i].target == &frontEndExitTarget) {
            if (menuBattleSettings.additionalPlayers > 0)
                tournamentMenu.entries[i].target = &allyMenu.header;
            else {
                if (menuBattleSettings.resumeFromPassword)
                    tournamentMenu.entries[i].target = playerVehicleMenus[0]->entries[selected].target;
                else
                    tournamentMenu.entries[i].target = playerVehicleMenus[0];
                tournamentMenu.entries[i].target->parent = &tournamentMenu.header;
            }
        }
    }
    for (i = 0; i < allyMenu.header.count; ++i) {
        if (classifyParticipantMenu(allyMenu.entries[i].target) ||
            allyMenu.entries[i].target == &frontEndExitTarget) {
            if (menuBattleSettings.additionalPlayers > 0) {
                if (menuBattleSettings.resumeFromPassword)
                    allyMenu.entries[i].target = playerVehicleMenus[0]->entries[selected].target;
                else
                    allyMenu.entries[i].target = playerVehicleMenus[0];
                allyMenu.entries[i].target->parent = &allyMenu.header;
            }
        }
    }
}

void resetAllyMenuLinks(void) {
    s32 entryIndex = 0;
    const Menu *active = activeFrontEndMenu;

    menuPlayerIndex = 0;
    menuOpponentIndex = 0;
    if (entryIndex < active->count) {
        Menu *allyHeader = &allyMenu.header;
        Menu *sentinel = &frontEndExitTarget;
        const Menu *entryCountMenu = active;
        do {
            Menu *target = allyHeader->entries[entryIndex].target;
            if (target && target != sentinel) {
                target->parent = allyHeader;
            }
        } while (++entryIndex < entryCountMenu->count);
    }
}

void updateDeathmatchMenuLinks(void) {
    BattleState *settings = &menuBattleSettings;
    s32 players = (s32)((u32)settings->viewportCount + settings->linked);
    s32 available = (s32)(8U - players);
    s32 excess = (s32)((u32)settings->cpuCarCount - available);
    s32 i;

    /* Cap CPU cars at the number of vehicle slots left by human players. */
    settings->cpuCarCount = (s32)((u32)(excess & (excess >> 31)) + available);
    if (players == 1 && settings->cpuCarCount == 0 && !isCheatEnabled(CHEAT_ALLOW_ZERO_CPU_CARS))
        settings->cpuCarCount = 1;

    for (i = 0; i < deathmatchMenu.header.count; i++) {
        if (classifyParticipantMenu(deathmatchMenu.entries[i].target)) {
            if (menuBattleSettings.cpuSelectionRule == CPU_CHOOSE_MANUALLY && menuBattleSettings.cpuCarCount > 0) {
                s32 j = 0;

                deathmatchMenu.entries[i].target = opponentMenus[0];
                while (j < menuBattleSettings.cpuCarCount - 1) {
                    opponentMenus[j]->entries[0].target = opponentMenus[j + 1];
                    ++j;
                }
                opponentMenus[j]->entries[0].target = playerVehicleMenus[0];
                playerVehicleMenus[0]->parent = opponentMenus[j];
            } else {
                deathmatchMenu.entries[i].target = playerVehicleMenus[0];
                playerVehicleMenus[0]->parent = &deathmatchMenu.header;
            }
        }
    }
}

/* The initialized count is in the password menu small-data segment. */
/* The initialized owner is password_entry_state.c. PsyQ emits the retail
 * GP accesses for these tentative small-data declarations. */
s32 passwordButtonCount;
extern const char unboundButtonText[];
extern u16 enteredPasswordButtons[];

void drawPasswordButtons(u8 *renderBuffer, s32 labelEndX, s32 rowY) {
    s32 slot, x = 96;
    s32 centerY = 120;

    slot = 0;
    do {
        const char *label = getControllerButtonLabel(enteredPasswordButtons[slot],
                                         controllerInputSlots[menuPlayerIndex].bindingProfile);
        if (slot < passwordButtonCount && label) {
            drawGameText(label, &controllerIconFont, x, centerY - controllerIconFont.height / 2,
                          (TextFrame *)renderBuffer, &((MenuBuffer *)renderBuffer)->head, 0);
        } else {
            drawGameText(unboundButtonText, &menuTextFont.font, x, centerY - menuTextFont.font.height / 2,
                          (TextFrame *)renderBuffer, &((MenuBuffer *)renderBuffer)->head, 0x12, 128, 128, 0, 1, 1);
        }
        x += 28;
    } while (++slot < 5);
}


extern s32 PsyqStrcmp(const char *left, const char *right);
extern s8 *PsyqStrcpy(s8 *dst, s8 *src);

void drawCardSaveTitle(u8 *src, s32 y, u8 *renderBuffer) {
    char glyphIds[40];
    u8 wideTitle[CARD_TITLE_BYTES + 2];
    s32 index;
    s32 sourceIndex;
    s32 lineBreak;
    u8 *out, *end;

    index = sizeof(wideTitle) - 1;
    end = wideTitle + sizeof(wideTitle) - 1;
    do {
        *end-- = 0;
    } while (--index >= 0);
    index = 0;
    sourceIndex = 0;
    out = wideTitle;
    do {
        s8 *cp = (s8 *)src + sourceIndex;
        if (*cp < 0) {
            *(CardTitleCode *)out = *(CardTitleCode *)cp;
            sourceIndex += 2;
        } else {
            s32 code = encodeCardTitleCharacter((u8)*cp);
            sourceIndex += 1;
            out[0] = (u32)code >> 8;
            wideTitle[index + 1] = code;
        }
        index += 2;
        out += 2;
    } while (index < CARD_TITLE_BYTES);

    index = CARD_TITLE_BYTES - 2;
    while (wideTitle[index] == 0x81) {
        /* Retail checks the preceding glyph's low byte while trimming. */
        if (wideTitle[index - 1] != 0x40) {
            break;
        }
        wideTitle[index] = 0;
        index -= 2;
    }

    if (cachedCardTitleGlyphCount == 0 || PsyqStrcmp((const char *)wideTitle, (const char *)cachedWideCardTitle) != 0) {
        PsyqStrcpy(cachedWideCardTitle, (s8 *)wideTitle);
        {
            TexturePlacement *places = terrainTexturePlacements;
            s32 textureX = (places[24].u >> 2) | ((places[24].texturePage << 6) & 0x7C0);
            s32 page = places[24].texturePage;
            s32 bankY = ((page << 4) & 0x100) + (((u32)page >> 2) & 0x200);
            s32 textureY = places[24].v | bankY;
            cachedCardTitleGlyphCount = uploadCardTitleGlyphs(wideTitle, textureX, textureY);
        }
    }

    if (cachedCardTitleGlyphCount > 18) {
        lineBreak = 18;
        while (lineBreak >= 14) {
            u8 *glyph = &wideTitle[2 * lineBreak];
            if (decodeCardTitleCharacter((glyph[0] << 8) | wideTitle[2 * lineBreak + 1]) == ' ')
                break;
            --lineBreak;
        }
        if (lineBreak == 13) {
            lineBreak = 18;
        }
    } else {
        lineBreak = 0;
    }

    index = 0;
    if (cachedCardTitleGlyphCount > 0) {
        do {
            glyphIds[index] = index + 0x41;
            index++;
        } while (index < cachedCardTitleGlyphCount);
    }
    glyphIds[index] = 0;

    {
        char *secondLine = glyphIds + lineBreak;
        GameFont *font = &menuIconFont;
        s32 lineY = y;
        if (lineBreak > 0)
            lineY += 20;
        {
            GpuTag *primitives = &((MenuFrame *)renderBuffer)->menuTags[1];
            drawGameText(secondLine, font, 160, lineY, (TextFrame *)renderBuffer, primitives, 0x14, 1, 1);
            if (lineBreak > 0) {
                *secondLine = 0;
                drawGameText(glyphIds, font, 160, y, (TextFrame *)renderBuffer, primitives, 0x14, 1, 1);
            }
        }
    }
}

extern ControllerLegend legendNextBack;

static inline void waitForAdvance(InputSlot *slots) {
    if (slots[menuPlayerIndex].buttons & 0x40) {
        InputSlot *held = slots;
        do {
            pollControllerInputs(held, 8);
        } while (!(held[menuPlayerIndex].flagsA & 0x40));
    }
}
static inline void restoreMenuAfterImage(void) {
    stopAllSampleVoices();
#ifdef TM3_OPM17
    if (gBattleState.battleMode == 2)
        playCdTrackList(1, 8, gBattleState.options.cdVolume);
    else
        playCdTrackList(1, gBattleState.level, gBattleState.options.cdVolume);
#else
    if (gBattleState.battleMode == 2)
        playCdTrackList(1, restoreMusicMixVolume, 8);
    else
        playCdTrackList(1, restoreMusicMixVolume, gBattleState.level);
#endif
    resetCardTransferState(0);
    cachedCardTitleGlyphCount = 0;
}

void showMenuImagePages(void) {
    u32 page;
    InputSlot *inputs;

    stopAllSampleVoices();
    VSync(2);
    startSampleAtDefaultPitch(0x11, 0, 0x3FFF, 0x3FFF);
    page = 0;
    inputs = controllerInputSlots;
    do {
        if (!loadMenuImage(page + 6, &legendNextBack)) {
            controllerInputSlots[menuPlayerIndex].flagsA |= 0x40;
            return;
        }
        {
            u16 buttons;
            for (;;) {
                pollControllerInputs(inputs, 8);
                buttons = inputs[menuPlayerIndex].buttons;
                if (!(buttons & 0x10)) {
                    if (!(buttons & 0x40))
                        continue;
                } else {
                    --page;
                }
                break;
            }
        }
        if (inputs[menuPlayerIndex].buttons & 0x40) {
            page++;
        }
    } while (page < 15);

    waitForAdvance(controllerInputSlots);
    restoreMenuAfterImage();
}

extern const ControllerLegend legendBack;

void showCharacterImage(void) {
    s32 selection, image, track;
    InputSlot *inputs;

    stopAllSampleVoices();
    VSync(2);
    startSampleAtDefaultPitch(0x11, 0, 0x3FFF, 0x3FFF);
    if (classifyParticipantMenu(activeFrontEndMenu->parent) == 1) {
        selection = menuBattleSettings.characters[menuPlayerIndex];
    } else {
        selection =
            menuBattleSettings.characters[menuBattleSettings.viewportCount + menuBattleSettings.linked + menuOpponentIndex];
    }

    if (selection == 4 && isCheatEnabled(CHEAT_ALTERNATE_FLOWER_POWER_IMAGE))
        image = 14;
    else
        image = selection;
    if (!loadMenuImage(image + 21, &legendBack)) {
        controllerInputSlots[menuPlayerIndex].buttons |= 0x10;
        return;
    }

    track = gBattleState.battleMode == 2 ? 8 : gBattleState.level;
    {
        s32 baseTrack, characterOffset;
        baseTrack = getCdAudioTrackCount();
        characterOffset = selection - 24;
#ifdef TM3_OPM17
        playCdTrackList(2, baseTrack + characterOffset, 16, track, gBattleState.options.cdVolume);
#else
        playCdTrackList(2, setIntroTrackMixVolume, baseTrack + characterOffset, track);
#endif
    }
    inputs = controllerInputSlots;
    do {
        pollControllerInputs(inputs, 8);
    } while (!(inputs[menuPlayerIndex].buttons & 0x10));

    restoreMenuAfterImage();
}

extern const char menuNoControllerText[];

void drawControllerLegend(RenderBuffer *frame, const ControllerLegend *legend) {
    char glyphs[32];
    u32 width;
    s32 i, x;

    if (controllerInputSlots[menuPlayerIndex].disconnectedFrames) {
        drawGameText(menuNoControllerText, &menuTextFont.font, 160, 208, (TextFrame *)frame, &frame->menu.menuTags[1],
                      0x14, 1, 1);
        return;
    }
    width = 0;
    for (i = 0; i < legend->count; i++) {
        if (legend->entries[i].buttons) {
            width += measureGameText(&controllerIconFont, legend->entries[i].buttons);
            width += 4;
        }
        if (legend->entries[i].label) {
            width += measureGameText(&menuTextFont.font, legend->entries[i].label);
            width += 8;
        }
    }
    x = (s32)(328U - width) / 2;
    for (i = 0; i < legend->count; i++) {
        if (legend->entries[i].buttons) {
            s32 j = 0;
            s32 y;
            while (legend->entries[i].buttons[j]) {
                if (controllerInputSlots[menuPlayerIndex].bindingProfile != 1) {
                    glyphs[j] = legend->entries[i].buttons[j];
                } else {
                    u8 glyph = legend->entries[i].buttons[j];
                    if (glyph == 'h')
                        glyphs[j] = 'a';
                    else if (glyph == 'c')
                        glyphs[j] = 'f';
                    else
                        glyphs[j] = glyph;
                }
                j++;
            }
            glyphs[j] = 0;
            y = 208 - (controllerIconFont.height - menuTextFont.font.lineHeight) / 2;
            x = (u32)drawGameText(glyphs, &controllerIconFont, x, y, (TextFrame *)frame,
                                   frame->menu.orderingTable, 0) +
                4;
        }
        if (legend->entries[i].label)
            x = (u32)drawGameText(legend->entries[i].label, &menuTextFont.font, x, 208, (TextFrame *)frame,
                                   frame->menu.orderingTable, 0x10, 1, 1) +
                8;
    }
}

extern s32 rsin(s32 angle);

void drawMenuLabel(const char *label, s32 x, s32 y, s32 index, s32 selected, u16 mask,
                   s32 enabled, const GameFont *font, RenderBuffer *frame) {
    s32 red, green, blue, pulse, shadowX, shadowY;

    if (index != selected) {

        drawGameText(label, font, x, y, (TextFrame *)frame, &frame->menu.menuTags[1], 0x12, activeMapSettings->textColor[0],
                      activeMapSettings->textColor[1], activeMapSettings->textColor[2], 1, 1);
        return;
    }

    menuLabelPulseAngle += gBattleState.battleMode == 2 ? 0x199 : 0x111;
    pulse = rsin(menuLabelPulseAngle) / 2 + 4096;

    red = (activeMapSettings->textColor[0] * pulse) >> 12;
    green = (activeMapSettings->textColor[1] * pulse) >> 12;
    blue = (activeMapSettings->textColor[2] * pulse) >> 12;

    enabled = enabled && (controllerInputSlots[menuPlayerIndex].inputFlags & mask) && selected != -1;
    if (enabled) {
        ++x;
        ++y;
        shadowY = shadowX = 0;
    } else {
        x -= 2;
        y -= 2;
        shadowY = shadowX = 3;
    }

    drawGameText(label, font, x, y, (TextFrame *)frame, &frame->menu.menuTags[1], (shadowX || shadowY) ? 0x12 : 2, red,
                  green, blue, shadowX, shadowY);
}

extern u8 menuCornerPalette[][3];

#define SET_XYWH(bar, _x, _y, _w, _h) \
    ((bar).vertex[0].screen.xy.x = (_x), (bar).vertex[0].screen.xy.y = (_y), \
     (bar).vertex[1].screen.xy.x = (_x) + (_w), (bar).vertex[1].screen.xy.y = (_y), \
     (bar).vertex[2].screen.xy.x = (_x), (bar).vertex[2].screen.xy.y = (_y) + (_h), \
     (bar).vertex[3].screen.xy.x = (_x) + (_w), (bar).vertex[3].screen.xy.y = (_y) + (_h))

static inline s32 fastAbs(s32 value) {
    s32 sign = value >> 31;
    return (value ^ sign) - sign;
}

static inline s32 signVal(s32 x) {
    return (x > 0) - (x < 0);
}

void drawActiveMenu(RenderBuffer *buffer) {
    s32 x, y, entryIndex, width;
    Menu *menu;

    {
        s32 i;
        for (i = 0; i < 3; i++) {
            gpuLinkPacket(buffer->menu.orderingTable, &buffer->menu.menuTags[i]);
        }
    }

    menu = activeFrontEndMenu;
    y = menu->top;
    if (menu == &mainMenu.header) {
        s32 i;
        for (i = 0; i < 4; i++) {
            if (menuCornerColors[i].current[0] == menuCornerColors[i].target[0]) {
                if (menuCornerColors[i].current[1] == menuCornerColors[i].target[1]) {
                    if (menuCornerColors[i].current[2] == menuCornerColors[i].target[2]) {
                        s32 color = nextGameRandom() % 8;
                        menuCornerColors[i].target[0] = menuCornerPalette[color][0];
                        menuCornerColors[i].target[1] = menuCornerPalette[color][1];
                        menuCornerColors[i].target[2] = menuCornerPalette[color][2];

                        menuCornerColors[i].step[0] = ((menuCornerColors[i].target[0] - menuCornerColors[i].current[0]) *
                                                     (gBattleState.battleMode == 2 ? 204 : 136) +
                                                 0x800) >> 12;
                        if (!menuCornerColors[i].step[0]) {
                            menuCornerColors[i].step[0] = signVal(menuCornerColors[i].target[0] - menuCornerColors[i].current[0]);
                        }

                        menuCornerColors[i].step[1] = ((menuCornerColors[i].target[1] - menuCornerColors[i].current[1]) *
                                                     (gBattleState.battleMode == 2 ? 204 : 136) +
                                                 0x800) >> 12;
                        if (!menuCornerColors[i].step[1]) {
                            menuCornerColors[i].step[1] = signVal(menuCornerColors[i].target[1] - menuCornerColors[i].current[1]);
                        }

                        menuCornerColors[i].step[2] = ((menuCornerColors[i].target[2] - menuCornerColors[i].current[2]) *
                                                     (gBattleState.battleMode == 2 ? 204 : 136) +
                                                 0x800) >> 12;
                        if (!menuCornerColors[i].step[2]) {
                            menuCornerColors[i].step[2] = signVal(menuCornerColors[i].target[2] - menuCornerColors[i].current[2]);
                        }
                    }
                }
            }

            if (fastAbs(menuCornerColors[i].current[0] - menuCornerColors[i].target[0]) < fastAbs(menuCornerColors[i].step[0])) {
                menuCornerColors[i].current[0] = menuCornerColors[i].target[0];
            } else {
                menuCornerColors[i].current[0] += menuCornerColors[i].step[0];
            }

            if (fastAbs(menuCornerColors[i].current[1] - menuCornerColors[i].target[1]) < fastAbs(menuCornerColors[i].step[1])) {
                menuCornerColors[i].current[1] = menuCornerColors[i].target[1];
            } else {
                menuCornerColors[i].current[1] += menuCornerColors[i].step[1];
            }

            if (fastAbs(menuCornerColors[i].current[2] - menuCornerColors[i].target[2]) < fastAbs(menuCornerColors[i].step[2])) {
                menuCornerColors[i].current[2] = menuCornerColors[i].target[2];
            } else {
                menuCornerColors[i].current[2] += menuCornerColors[i].step[2];
            }
        }

        buffer->menu.logo.vertex[0].command.rgb[0] = menuCornerColors[0].current[0];
        buffer->menu.logo.vertex[0].command.rgb[1] = menuCornerColors[0].current[1];
        buffer->menu.logo.vertex[0].command.rgb[2] = menuCornerColors[0].current[2];
        buffer->menu.logo.vertex[1].command.rgb[0] = menuCornerColors[1].current[0];
        buffer->menu.logo.vertex[1].command.rgb[1] = menuCornerColors[1].current[1];
        buffer->menu.logo.vertex[1].command.rgb[2] = menuCornerColors[1].current[2];
        buffer->menu.logo.vertex[2].command.rgb[0] = menuCornerColors[2].current[0];
        buffer->menu.logo.vertex[2].command.rgb[1] = menuCornerColors[2].current[1];
        buffer->menu.logo.vertex[2].command.rgb[2] = menuCornerColors[2].current[2];
        buffer->menu.logo.vertex[3].command.rgb[0] = menuCornerColors[3].current[0];
        buffer->menu.logo.vertex[3].command.rgb[1] = menuCornerColors[3].current[1];
        buffer->menu.logo.vertex[3].command.rgb[2] = menuCornerColors[3].current[2];
        gpuLinkPacket(&buffer->menu.menuTags[1], &buffer->menu.logo.tag);
        gpuLinkPacket(&buffer->menu.menuTags[1], &buffer->menu.logoOverlay.tag);
    } else if (menu->title) {
        GameFont *titleFont = &largeTextFont.font;
        s32 center;
        s32 i;

        if (gBattleState.battleMode == 2 && classifyParticipantMenu(menu)) {
            center = 240;
        } else {
            center = 160;
        }
        width = centerGameText(&x, titleFont, activeFrontEndMenu->title, 2 * center);
        drawGameText(activeFrontEndMenu->title, titleFont, x, y, (TextFrame *)buffer,
                      &buffer->menu.menuTags[1], TEXT_COLOR | TEXT_SHADOW,
                      activeMapSettings->titleTextColor[0], activeMapSettings->titleTextColor[1],
                      activeMapSettings->titleTextColor[2], 1, 1);
        y--;

        SET_XYWH(buffer->menu.titleBands[0], x - 12, y - 2, width + 24,
                 (titleFont->lineHeight + 4) >> 1);
        SET_XYWH(buffer->menu.titleBands[1], x - 12,
                 (y - 2) + ((titleFont->lineHeight + 4) >> 1),
                 width + 24,
                 (titleFont->lineHeight + 4) >> 1);

        buffer->menu.titleBorder[0].x = buffer->menu.titleBands[0].vertex[0].screen.xy.x - 1;
        buffer->menu.titleBorder[0].y = buffer->menu.titleBands[0].vertex[0].screen.xy.y - 1;
        buffer->menu.titleBorder[0].width = buffer->menu.titleBands[0].vertex[3].screen.xy.x - buffer->menu.titleBands[0].vertex[0].screen.xy.x + 1;
        buffer->menu.titleBorder[0].height = 1;

        buffer->menu.titleBorder[1].x = buffer->menu.titleBorder[0].x + buffer->menu.titleBorder[0].width;
        buffer->menu.titleBorder[1].y = buffer->menu.titleBorder[0].y;
        buffer->menu.titleBorder[1].width = 1;
        buffer->menu.titleBorder[1].height = buffer->menu.titleBands[1].vertex[3].screen.xy.y - buffer->menu.titleBands[0].vertex[0].screen.xy.y + 1;

        buffer->menu.titleBorder[2].x = buffer->menu.titleBands[0].vertex[0].screen.xy.x;
        buffer->menu.titleBorder[2].y = buffer->menu.titleBands[1].vertex[2].screen.xy.y;
        buffer->menu.titleBorder[2].width = buffer->menu.titleBorder[0].width;
        buffer->menu.titleBorder[2].height = buffer->menu.titleBorder[0].height;

        buffer->menu.titleBorder[3].x = buffer->menu.titleBorder[0].x;
        buffer->menu.titleBorder[3].y = buffer->menu.titleBorder[0].y + 1;
        buffer->menu.titleBorder[3].width = buffer->menu.titleBorder[1].width;
        buffer->menu.titleBorder[3].height = buffer->menu.titleBorder[1].height;

        gpuLinkPacket(&buffer->menu.menuTags[1], &buffer->menu.titleBands[0].tag);
        gpuLinkPacket(&buffer->menu.menuTags[1], &buffer->menu.titleBands[1].tag);
        gpuLinkPacket(&buffer->menu.menuTags[1], (GpuTag *)&buffer->menu.titleMode);
        for (i = 0; i < 4; i++) {
            gpuLinkPacket(&buffer->menu.menuTags[1], &buffer->menu.titleBorder[i].tag);
        }
    }

    {
        Menu *m = activeFrontEndMenu;
        const ControllerLegend *legend;
        entryIndex = m->selected == -1 ? 0 : m->selected;
        legend = m->entries[entryIndex].instructions;
        if (legend) {
            drawControllerLegend(buffer, legend);
        }
    }

    y = activeFrontEndMenu->entryY;
    for (entryIndex = 0; entryIndex < activeFrontEndMenu->count; ++entryIndex) {
        Menu *m = activeFrontEndMenu;
        s32 (*isSelectable)(void);
        GameFont *font;
        if (m->entryX != -1) {
            x = m->entryX;
        } else {
            centerGameText(&x, &menuTextFont.font, m->entries[entryIndex].label, 320);
        }
        isSelectable = activeFrontEndMenu->entries[entryIndex].isSelectable;
        font = &menuTextFont.font;
        if (isSelectable && !isSelectable()) {
            drawGameText(activeFrontEndMenu->entries[entryIndex].label, font, x, y,
                          (TextFrame *)buffer, &buffer->menu.menuTags[1], 3,
                          activeMapSettings->textColor[0] >> 1,
                          activeMapSettings->textColor[1] >> 1,
                          activeMapSettings->textColor[2] >> 1);
        } else {
            drawMenuLabel(activeFrontEndMenu->entries[entryIndex].label, x, y, entryIndex,
                          activeFrontEndMenu->selected, 0x40,
                          activeFrontEndMenu->entries[activeFrontEndMenu->selected].target != 0,
                          font, buffer);
        }
        m = activeFrontEndMenu;
        if ((entryIndex == m->selected || m->entries[entryIndex].drawWhenInactive) &&
            m->entries[entryIndex].draw) {
            width = measureGameText(&menuTextFont.font, m->entries[entryIndex].label);
            activeFrontEndMenu->entries[entryIndex].draw((u8 *)buffer, x + width, y);
        }
        y += menuTextFont.font.lineHeight + activeFrontEndMenu->entrySpacing;
    }

    if (gBattleState.battleMode != 2) {
        gpuLinkPacket(buffer->menu.orderingTable, &buffer->menu.background[0].tag);
        gpuLinkPacket(buffer->menu.orderingTable, &buffer->menu.background[1].tag);
        gpuLinkPacket(buffer->menu.orderingTable, (GpuTag *)&buffer->menu.backgroundMode);
    } else if (classifyParticipantMenu(activeFrontEndMenu)) {
        gpuLinkPacket(buffer->menu.orderingTable, &buffer->menu.sidePanels[0].tag);
        gpuLinkPacket(buffer->menu.orderingTable, &buffer->menu.sidePanels[1].tag);
        gpuLinkPacket(buffer->menu.orderingTable, (GpuTag *)&buffer->menu.sidePanelMode);
        gpuLinkPacket(buffer->menu.orderingTable, &buffer->menu.sideSprite.tag);
        gpuLinkPacket(buffer->menu.orderingTable, (GpuTag *)&buffer->menu.sideSpriteMode);
    }
}

static inline s32 exchangeLinkMenuWord(void *word) {
    u32 role = getLinkRole();
    u32 sendBytes = (role == LINK_HOST) * sizeof(s32);
    u32 receiveBytes = getLinkRole() != LINK_HOST ? 4 : 0;
    return transferLinkBlock(word, sendBytes, word, receiveBytes);
}

void synchronizeLinkBattleMenu(void) {
    u32 index;
    u32 sendBytes;
    u32 receiveBytes;
    s32 *rule;
    BattleState *state;
    s32 *characters;
    BattleParticipant *participants;
    s32 enabled, complete;
    s32 handshakeStatus, rulesStatus, playerStatus, difficultyStatus;
    s32 seedStatus, characterStatus, participantStatus;

    activeFrontEndMenu->entries[0].target = 0;
    if (getLinkRole() == LINK_HOST) {
        menuBattleSettings.randomSeed = sampleBattleRandomSeed();
    }
    handshakeStatus = performLinkHandshake(LINK_START_BATTLE_MENU, 1);
    if (handshakeStatus != 1) return;
    sendBytes = (getLinkRole() == LINK_HOST) * sizeof(s32);
    receiveBytes = (getLinkRole() != LINK_HOST) * sizeof(s32);
    rule = &menuBattleSettings.eliminationMode;
    state = &menuBattleSettings;
    rulesStatus = transferLinkBlock(rule, sendBytes, rule, receiveBytes);
    if (rulesStatus != handshakeStatus) return;
    playerStatus = transferLinkBlock(&state->viewportCount, 4, &state->linked, 4);
    if (playerStatus != rulesStatus) return;
    difficultyStatus = exchangeLinkMenuWord(&state->difficulty);
    if (difficultyStatus != playerStatus) return;
    seedStatus = exchangeLinkMenuWord(&state->randomSeed);
    if (seedStatus != difficultyStatus) return;

    characters = state->characters;
    characterStatus = transferLinkBlock(
        characters, (u32)state->viewportCount * sizeof(s32),
        &characters[state->viewportCount], (u32)state->linked * sizeof(s32));
    if (characterStatus != seedStatus) return;
    participants = state->participants;
    participantStatus = transferLinkBlock(
        participants, (u32)state->viewportCount * sizeof(BattleParticipant),
        &participants[state->viewportCount],
        (u32)state->linked * sizeof(BattleParticipant));
    if (participantStatus != characterStatus) return;
    if (exchangeLinkRulesForBattleMode(state) != participantStatus) return;

    complete = 1;
    for (index = 0; index < CHEAT_CODE_COUNT; index++) {
        enabled = isCheatEnabled(index);
        if (!exchangeLinkMenuWord(&enabled)) {
            complete = 0;
            break;
        }
        if (getLinkRole() == LINK_CLIENT) {
            if (enabled) {
                enableCheat(index);
            } else {
                clearCheat(index);
            }
        }
    }
    if (!complete) return;
    activeFrontEndMenu->entries[0].target = &frontEndExitTarget;
    controllerInputSlots[menuPlayerIndex].flagsA |= 0x40;
}

s32 passwordAwaitingConfirm;
extern const ControllerLegend legendDoneBack;
extern void generateCampaignPassword(s32 difficulty, s32 level, s32 character, u16 *buttons);
extern s32 equalPasswordButtonSequences(const u16 *left, const u16 *right);

static inline InputSlot *currentPasswordInput(void) {
    InputSlot *slots = controllerInputSlots;
    s32 player = menuPlayerIndex;
    return slots + player;
}

void updatePasswordMenu(void) {
    s32 difficulty, level, character, entry, matches;
    u16 candidate[6];

    activeFrontEndMenu->entries[0].target = 0;
    if (passwordButtonCount < 5) {
        InputSlot *input;
        setMenuBackEnabled(0);
        input = currentPasswordInput();
        if (input->buttons) {
            s32 slot = passwordButtonCount;
            enteredPasswordButtons[slot] = input->buttons;
            passwordButtonCount = slot + 1;
            if ((input->inputFlags & 0x40) && passwordButtonCount == 5) {
                passwordAwaitingConfirm = 1;
            }
        }
        return;
    }
    if (passwordAwaitingConfirm) {
        InputSlot *input = currentPasswordInput();
        if (input->flagsA & 0x40) {
            input->flagsA &= ~0x40;
            passwordAwaitingConfirm = 0;
        }
        if (passwordAwaitingConfirm) {
            return;
        }
    }

    enteredPasswordButtons[5] = 0;
    if (activatePasswordCheat(enteredPasswordButtons) != -1) {
        spawnEntity(ENTITY_TRACKED_SOUND, 0xB, 0);
    } else {
        matches = 0;
        for (difficulty = 0; difficulty < 3; difficulty++) {
            for (level = 1; level < 8; level++) {
                for (character = 0; character < 16; character++) {
                    if (character == 14 || character == 15) continue;
                    generateCampaignPassword(difficulty, level, character, candidate);
                    if (!equalPasswordButtonSequences(enteredPasswordButtons, candidate)) continue;

                    menuBattleSettings.level = level;
                    menuBattleSettings.characters[0] = character;
                    menuBattleSettings.difficulty = difficulty;
                    menuBattleSettings.resumeFromPassword = 1;
                    menuBattleSettings.eliminationMode = 0;
                    menuBattleSettings.additionalPlayers = 0;
                    menuBattleSettings.viewportCount = 1;
                    menuBattleSettings.linked = 0;
                    playerVehicleMenus[0]->parent = &mainMenu.header;
                    matches++;
                    for (entry = 0; entry < playerVehicleMenus[0]->count; entry++) {
                        if (classifyParticipantMenu(playerVehicleMenus[0]->entries[entry].target) ||
                            playerVehicleMenus[0]->entries[entry].target == &frontEndExitTarget) {
                            playerVehicleMenus[0]->entries[entry].target = &frontEndExitTarget;
                        }
                    }
                    playerVehicleMenus[0]->entries[0].instructions = &legendDoneBack;
                    activeFrontEndMenu->entries[0].target = playerVehicleMenus[0];
                    controllerInputSlots[menuPlayerIndex].flagsA |= 0x40;
                }
            }
        }
        if (matches > 0) {
            spawnEntity(ENTITY_TRACKED_SOUND, 0, 0);
        } else {
            spawnEntity(ENTITY_TRACKED_SOUND, 0x15, 0);
        }
    }

    passwordButtonCount = 0;
    setMenuBackEnabled(1);
    {
        InputSlot *input = currentPasswordInput();
        input->buttons |= 0x10;
        input->inputFlags |= 0x10;
    }
}

extern BattleOptions savedMenuOptions;
extern BattleParticipantSettings savedMenuParticipantSettings[4];
extern s32 PsyqBcmp(u8 *left, u8 *right, s32 size);
extern s32 rcos(s32 angle);

static inline void setMenuVector(TransformVector *v, s32 x, s32 y, s32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void pollMenuTransitionInputs(void) {
    pollControllerInputs(controllerInputSlots, 8);
    pollControllerInputs(controllerInputSlots, 8);
    pollControllerInputs(controllerInputSlots, 8);
}

static inline void moveFrameSelection(s32 up) {
    Menu *menu;
    do {
        menu = activeFrontEndMenu;
        if (up) {
            if (menu->selected == 0)
                menu->selected = menu->count - 1;
            else
                --menu->selected;
        } else {
            if (menu->selected == menu->count - 1)
                menu->selected = 0;
            else
                ++menu->selected;
        }
    } while (activeFrontEndMenu->entries[activeFrontEndMenu->selected].isSelectable &&
             !activeFrontEndMenu->entries[activeFrontEndMenu->selected].isSelectable());
}

void updateFrontEndMenu(void) {
    TransformVector center;
    TransformVector eye;
    Menu *menu;
    Menu *parent;
    s32 angle, distance, height;
    s32 character;
    s32 player;
    s32 settingsChanged;
    s32 selected;
    u16 buttons;

    if (frontEndEntryPending != 0) {
        s32 slot;

        /* Keep the previous settings for the save prompt when leaving the menu. */
        savedMenuOptions = menuBattleSettings.options;
        menuBattleSettings.options = gBattleState.options;
        for (slot = 0; slot < 4; ++slot) {
            savedMenuParticipantSettings[slot] = menuBattleSettings.participants[slot].settings;
            menuBattleSettings.participants[slot].settings = gBattleState.participants[slot].settings;
        }
    }

    if (!cardMenuTransferActive && isCheatEnabled(CHEAT_SAVE_SETTINGS)) {
        pollCardContents(terrainTexturePlacements + CARD_ICON_FIRST_PLACEMENT);
    }
    if (((controllerInputSlots[0].buttons & 0x800) ||
         ((u32)controllerInputSlots[0].idleFrames >= (gBattleState.battleMode != 2 ? 1800u : 1200u))) &&
        activeFrontEndMenu == &mainMenu.header && gBattleState.battleMode != 2) {
        controllerInputSlots[0].idleFrames = 0;
        gBattleState.battleMode = 0;
        resetCardTransferState(0);
        cachedCardTitleGlyphCount = 0;
        return;
    }
    if (activeFrontEndMenu->update)
        activeFrontEndMenu->update();
    selected = 0;
    if (activeFrontEndMenu->selected != -1)
        selected = activeFrontEndMenu->selected;
    if (activeFrontEndMenu->entries[selected].updateSelected)
        activeFrontEndMenu->entries[selected].updateSelected();
    {
        InputSlot *slots = controllerInputSlots;
        InputSlot *input = &slots[menuPlayerIndex];

        if (input->flagsA & 0x40) {
            selected = 0;
            if (activeFrontEndMenu->selected != -1)
                selected = activeFrontEndMenu->selected;
            if (activeFrontEndMenu->entries[selected].target) {
                settingsChanged = 0;
                if (activeFrontEndMenu->entries[selected].target == &frontEndExitTarget &&
                    activeFrontEndMenu != &saveSettingsPromptMenu.header && activeFrontEndMenu != &savedSettingsMenu.header &&
                    activeFrontEndMenu != &waitingForConsoleMenu.header) {
                    settingsChanged = PsyqBcmp(
                        (u8 *)&menuBattleSettings.options, (u8 *)&savedMenuOptions, sizeof(BattleOptions)) != 0;

                    for (player = 0; player < 4; player++) {
                        BattleParticipantSettings *settings = &menuBattleSettings.participants[player].settings;
                        if (PsyqBcmp((u8 *)settings, (u8 *)&savedMenuParticipantSettings[player], sizeof(*settings)))
                            settingsChanged = 1;
                    }
                }
                if (settingsChanged && !isCheatEnabled(CHEAT_SAVE_SETTINGS))
                    settingsChanged = 0;
                if (settingsChanged) {
                    Menu *previous = activeFrontEndMenu;
                    activeFrontEndMenu = &saveSettingsPromptMenu.header;
                    saveSettingsPromptMenu.header.parent = previous;
                } else if (getLinkRole() && activeFrontEndMenu->entries[selected].target == &frontEndExitTarget &&
                           activeFrontEndMenu != &waitingForConsoleMenu.header) {
                    waitingForConsoleMenu.header.parent = activeFrontEndMenu;
                    activeFrontEndMenu = &waitingForConsoleMenu.header;
                } else {
                    activeFrontEndMenu = activeFrontEndMenu->entries[selected].target;
                }
                pollMenuTransitionInputs();
                spawnEntity(ENTITY_TRACKED_SOUND, 0x11, 0);
            }
        } else if ((input->buttons & 0x10) && (menuBackEnabled != 0)) {
            parent = activeFrontEndMenu->parent;
            if (parent != 0) {
                activeFrontEndMenu = parent;
                pollMenuTransitionInputs();
                spawnEntity(ENTITY_TRACKED_SOUND, 0x13, 0);
            }
        } else if (activeFrontEndMenu->selected != -1) {
            buttons = controllerInputSlots[menuPlayerIndex].buttons;
            if (buttons & 0x1000) {
                moveFrameSelection(1);
                spawnEntity(ENTITY_TRACKED_SOUND, 0x12, 0);
            } else if (buttons & 0x4000) {
                moveFrameSelection(0);
                spawnEntity(ENTITY_TRACKED_SOUND, 0x12, 0);
            }
        }
    }

    if (activeFrontEndMenu == &frontEndExitTarget) {
        gBattleState.exitReason = 3;
    } else if (gBattleState.battleMode != 2 &&
               activeFrontEndMenu == &mainMenu.header && (controllerInputSlots[0].inputFlags & 15) == 15) {
        gBattleState.exitReason = 4;
    } else if (gBattleState.battleMode == 2 &&
               activeFrontEndMenu == &mainMenu.header &&
               ((u32)controllerInputSlots[0].idleFrames >= (gBattleState.battleMode != 2 ? 1800u : 1200u))) {
        gBattleState.exitReason = 1;
    }
    if (gBattleState.exitReason != 0) {
        controllerInputSlots[0].idleFrames = 0;
        activeFrontEndMenu = &mainMenu.header;
        menuPlayerIndex = 0;
        uploadedPreviewCharacter = -1;
        gBattleState.battleMode = 0;
        resetCardTransferState(0);
        cachedCardTitleGlyphCount = 0;
        frontEndEntryPending = 1;
        return;
    }
    if (activeFrontEndMenu->selected != -1) {
        while (activeFrontEndMenu->entries[activeFrontEndMenu->selected].isSelectable) {
            if (activeFrontEndMenu->entries[activeFrontEndMenu->selected].isSelectable())
                break;
            menu = activeFrontEndMenu;
            if (menu->selected == menu->count - 1)
                menu->selected = 0;
            else
                menu->selected++;
        }
    }
    if (gBattleState.battleMode == 2) {
        if (frontEndEntryPending != 0) {
            previousFrontEndMenu = 0;
        }
        if (classifyParticipantMenu(activeFrontEndMenu) != 0) {
            if (participantPreviewLayoutActive == 0) {
                gBattleState.layoutIndex[0] = 1;
                DrawSync(0);
                configureViewportBuffers(renderBuffers);
                initializeHudFrame(&renderBuffers[0].hud);
                initializeHudFrame(&renderBuffers[1].hud);
                participantPreviewLayoutActive = 1;
            }
            if (classifyParticipantMenu(activeFrontEndMenu) == 1) {
                character = menuBattleSettings.characters[menuPlayerIndex];
            } else {
                character = menuBattleSettings.characters[
                    menuBattleSettings.viewportCount + menuBattleSettings.linked + menuOpponentIndex];
            }
            if (uploadedPreviewCharacter != character) {
                uploadTimImage(characterPreviewImages[character]);
                uploadedPreviewCharacter = character;
            }
        } else {
            if (participantPreviewLayoutActive != 0) {
                gBattleState.layoutIndex[0] = 0;
                DrawSync(0);
                configureViewportBuffers(renderBuffers);
                initializeHudFrame(&renderBuffers[0].hud);
                initializeHudFrame(&renderBuffers[1].hud);
                participantPreviewLayoutActive = 0;
            }
            if (previousFrontEndMenu != activeFrontEndMenu) {
                s32 x, z;

                playerViews[0].selectedEntity = 0;
                angle = nextGameRandom() % 4096;
                distance = nextGameRandom() % 5976 + 1024;
                height = nextGameRandom() % 1024 - 2048;
                x = (s32)((u32)distance * rsin(angle) + 2048) >> 12;
                z = (s32)((u32)distance * rcos(angle) + 2048) >> 12;
                {
                    TransformVector *v = &eye;
                    v->x = x;
                    v->y = height;
                    v->z = z;
                }
                setMenuVector(&center, 0, 0, 0);
                aimPlayerViewAt(&playerViews[0], &eye, &center);
            }
        }
        if (previousFrontEndMenu != activeFrontEndMenu) {
            previousFrontEndMenu = activeFrontEndMenu;
        }
    }
    if (frontEndEntryPending != 0) {
        frontEndEntryPending = 0;
    }
}

extern const ControllerLegend legendEditBindings, legendHitButtonToAdd;

void updateControllerBindingMenu(void) {
    InputSlot *inputs, *slot;
    s32 player;
    u16 released;

    if (bindingCaptureActive == 0) {
        activeFrontEndMenu->entries[0].instructions = &legendEditBindings;
        selectedBindingAction = moveMenuGridSelection(menuPlayerIndex, selectedBindingAction, BIND_ACTION_COUNT, -2);

        inputs = controllerInputSlots;
        player = menuPlayerIndex;
        slot = &inputs[player];
        if (slot->flagsA & 0x800)
            menuBattleSettings.participants[player].settings.bindings[slot->bindingProfile].buttons[selectedBindingAction] = 0;
        if (inputs[menuPlayerIndex].flagsA & 0x40) {
            bindingCaptureActive = 1;
            setMenuBackEnabled(0);
        }

        {
            InputSlot *presetSlot;

            player = menuPlayerIndex;
            presetSlot = &inputs[player];
            if (presetSlot->flagsA & 8) {
                setDefaultControllerBindings(&menuBattleSettings, player, presetSlot->bindingProfile);
            }
        }
        player = menuPlayerIndex;
        slot = &inputs[player];
        if ((slot->inputFlags & 3) == 3)
            setAlternateControllerBindings(&menuBattleSettings, player, slot->bindingProfile);
    } else {
        s32 activePlayer;
        InputSlot *activeInput;
        InputSlot *activeSlots;

        activeFrontEndMenu->entries[0].instructions = &legendHitButtonToAdd;
        activeSlots = controllerInputSlots;
        activePlayer = menuPlayerIndex;
        activeInput = &activeSlots[activePlayer];
        released = activeInput->flagsA;
        if (released && !(released & 0x900)) {
            s32 profile = activeInput->bindingProfile;
            s32 selection = selectedBindingAction;

            bindingCaptureActive = 0;
            menuBattleSettings.participants[activePlayer].settings.bindings[profile].buttons[selection] |= released;
            setMenuBackEnabled(1);
        }
    }
}
