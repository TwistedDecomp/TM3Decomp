#include "battle_state.h"
#include "front_end_menus.h"
#include "controller_legend.h"
#include "menu_primitives.h"

extern const char menuPureLunacyText[];
extern const char menuTwistedMetalText[];
extern const char menuCreamPuffText[];
extern const char menuDeathmatchText[];
extern const char menuTournamentText[];
extern const char menuOnceByThePlayerText[];
extern const char menuEveryWorldText[];
extern const char menuOnlyOnceText[];
extern const char menuLookBackText[];
extern const char menuUseSelectedWeaponText[];
extern const char menuMachineGunsText[];
extern const char menuWeaponSelectDownText[];
extern const char menuWeaponSelectUpText[];
extern const char menuEmergencyBrakeText[];
extern const char menuSteerRightText[];
extern const char menuSteerLeftText[];
extern const char menuAcceptChangesText[];
extern const char menuSettingsText[];
extern const char menuPasswordText[];
extern const char menuNewGameText[];
extern const char menuWaitingForOtherConsoleText[];
extern const char menuLinkedGameText[];
extern const char menuDifficultyText[];
extern const char menuGameTypeText[];
extern const char menuPoolLivesText[];
extern const char menuCpuAllyText[];
extern const char menuCpuCarsText[];
extern const char menuMatchCountSuffix[];
extern const char menuGameEndsWhenText[];
extern const char menuCpuCarsChosenText[];
extern const char menuChosenWorldText[];
extern const char menuDeathmatchCustomText[];
extern const char menuOpponent1Text[];
extern const char menuOpponent2Text[];
extern const char menuOpponent3Text[];
extern const char menuOpponent4Text[];
extern const char menuOpponent5Text[];
extern const char menuOpponent6Text[];
extern const char menuOpponent7Text[];
extern const char menuPlayerSettingsText[];
extern const char menuPlayer1Text[];
extern const char menuPlayer2Text[];
extern const char menuPlayer3Text[];
extern const char menuPlayer4Text[];
extern const char menuAbbreviatedDisplayText[];
extern const char menuVibrationText[];
extern const char menuButtonSettingsText[];
extern const char menuMemoryCardText[];
extern const char menuLoadGameText[];
extern const char menuSkipDisplayFramesText[];
extern const char menuInGameMenuText[];
extern const char menuDitheredDisplayText[];
extern const char menuAdjustScreenText[];
extern const char menuMusicVolumeText[];
extern const char menuSoundFxVolumeText[];
extern const char menuSaveSettingsText[];
extern const char menuChooseMemoryCardBlockText[];
extern const char menuOverwriteText[];
extern const char menuSavingSettingsText[];
extern const char menuSavedSettingsText[];
extern const char menuErrorWhileSavingText[];
extern const char menuFormatMemoryCardText[];
extern const char menuFormattingMemoryCardText[];
extern const char menuFormattedMemoryCardText[];
extern const char menuErrorWhileFormattingText[];
extern char menuYesLabel[];
extern char menuNoLabel[];
extern char menuTurboLabel[];
extern char menuReverseLabel[];
extern char menuGasLabel[];
extern char menuBrakeLabel[];
extern char menuCreditsLabel[];
extern char menuBlankLabel[];
extern char menuPlayersLabel[];
extern char menuInfoLabel[];
extern char menuVehicleLabel[];
extern char menuAllyLabel[];
extern char menuCustomLabel[];
extern char menuWorldLabel[];
extern const ControllerLegend legendSelect;
extern const ControllerLegend legendContinue;
extern const ControllerLegend legendBack;
extern const ControllerLegend legendSelectBack;
extern const ControllerLegend legendSelectCancelChanges;
extern const ControllerLegend legendAcceptCancelChanges;
extern const ControllerLegend legendChooseSlot;
extern const ControllerLegend legendAdjustCancelChanges;
extern const ControllerLegend legendChangeBack;
extern const ControllerLegend legendChangeBackDone;
extern const ControllerLegend legendChangeCancelChanges;
extern const ControllerLegend legendEditBindings;
extern const ControllerLegend legendEnterPassword;
extern const ControllerLegend legendCenterScreenBack;

extern s32 canEditLocalGameRules(void);
extern void showMenuImagePages(void);
extern void showCharacterImage(void);
extern void restorePlayerSettingsOnBack(void);
extern void acceptPlayerSettings(void);
extern void updateControllerBindingMenu(void);
extern void updateVibrationChoice(void);
extern void updateAbbreviatedDisplayChoice(void);
extern void resetCardBlockSelection(void);
extern s32 canSelectCardSave(void);
extern void chooseCardSaveTarget(void);
extern void updateCardSlotMenu(void);
extern void flagUnavailableCardSlot(void);
extern void updateCardSaveMenu(void);
extern void updateCardFormatPrompt(void);
extern void updateCardCheckMenu(void);
extern void updatePasswordMenu(void);
extern void resetMainMenuLinkState(void);
extern void chooseNewGameTarget(void);
extern void pollJoinMenuHandshake(void);
extern void synchronizeLinkBattleMenu(void);
extern void updateNewGameMenu(void);
extern void updateGameTypeChoice(void);
extern void updatePlayerCountChoice(void);
extern void updateDifficultyChoice(void);
extern void updatePlayerMenuLinks(void);
extern s32 canChooseCpuAlly(void);
extern void updateCpuAllyChoice(void);
extern s32 canPoolTournamentLives(void);
extern void updatePoolLivesChoice(void);
extern void updateDeathmatchWorldChoice(void);
extern void updateCpuCarCountChoice(void);
extern void updateOpponentVehicleChoice(void);
extern void updateAllyVehicleChoice(void);
extern void updatePlayerVehicleChoice(void);
extern void resetAllyMenuLinks(void);
extern void updateDeathmatchMenuLinks(void);
extern void linkOpponent1Submenus(void);
extern void linkOpponent2Submenus(void);
extern void linkOpponent3Submenus(void);
extern void linkOpponent4Submenus(void);
extern void linkOpponent5Submenus(void);
extern void linkOpponent6Submenus(void);
extern void linkOpponent7Submenus(void);
extern void linkPlayer1Submenus(void);
extern void linkPlayer2Submenus(void);
extern void linkPlayer3Submenus(void);
extern void linkPlayer4Submenus(void);
extern void updateSettingsMenu(void);
extern void acceptMenuSettings(void);
extern void adjustMenuScreenPosition(void);
extern void updateSoundVolumeChoice(void);
extern void updateMusicVolumeChoice(void);
extern void updateDitherChoice(void);
extern void updateInGameMenuChoice(void);
extern void updateSkipFramesChoice(void);

/* Each writable header is immediately followed by its selectable entries. */
const char *difficultyChoices[3] = {
    menuCreamPuffText,
    menuTwistedMetalText,
    menuPureLunacyText,
};

const char *worldRepeatChoices[3] = {
    menuOnlyOnceText,
    menuEveryWorldText,
    menuOnceByThePlayerText,
};

const char *bindingActionLabels[12] = {
    menuSteerLeftText,
    menuSteerRightText,
    menuBrakeLabel,
    menuEmergencyBrakeText,
    menuGasLabel,
    menuReverseLabel,
    menuWeaponSelectUpText,
    menuWeaponSelectDownText,
    menuMachineGunsText,
    menuUseSelectedWeaponText,
    menuTurboLabel,
    menuLookBackText,
};

MenuWith4Entries mainMenu = {
    { 0, 0, -1, 108, 10, 0, 0, resetMainMenuLinkState, 4, 0 },
    {
        { menuNewGameText, &newGameMenu.header, &legendSelect, chooseNewGameTarget, 0, 0, 0 },
        { menuPasswordText, &passwordMenu.header, &legendSelect, 0, 0, 0, 0 },
        { menuSettingsText, &settingsMenu.header, &legendSelect, 0, 0, 0, 0 },
        { menuCreditsLabel, &creditsMenu.header, &legendSelect, 0, 0, 0, 0 },
    }
};

MenuWith1Entry waitingForConsoleMenu = {
    { menuWaitingForOtherConsoleText, 80, -1, 120, 10, 0, 0, synchronizeLinkBattleMenu, 1, -1 },
    {
        { menuBlankLabel, 0, &legendBack, 0, 1, 0, 0 },
    }
};

MenuWith2Entries waitingForLinkMenu = {
    { menuWaitingForOtherConsoleText, 80, -1, 120, 10, 0, &linkedGameMenu.header, pollJoinMenuHandshake, 2, -1 },
    {
        { menuYesLabel, 0, &legendBack, 0, 1, 0, 0 },
        { menuNoLabel, 0, &legendBack, 0, 1, 0, 0 },
    }
};

MenuWith2Entries linkedGameMenu = {
    { menuLinkedGameText, 80, -1, 120, 10, 0, &mainMenu.header, 0, 2, 0 },
    {
        { menuYesLabel, &waitingForLinkMenu.header, &legendSelectBack, 0, 1, 0, 0 },
        { menuNoLabel, &newGameMenu.header, &legendSelectBack, 0, 1, 0, 0 },
    }
};

MenuWith3Entries newGameMenu = {
    { menuNewGameText, 40, 20, 80, 10, 0, &mainMenu.header, updateNewGameMenu, 3, 0 },
    {
        { menuGameTypeText, &tournamentMenu.header, &legendChangeBackDone, updateGameTypeChoice, 1, drawGameTypeChoice, canEditLocalGameRules },
        { menuPlayersLabel, &tournamentMenu.header, &legendChangeBackDone, updatePlayerCountChoice, 1, drawPlayerCountMenu, 0 },
        { menuDifficultyText, &tournamentMenu.header, &legendChangeBackDone, updateDifficultyChoice, 1, drawDifficultyChoice, canEditLocalGameRules },
    }
};

MenuWith2Entries tournamentMenu = {
    { menuTournamentText, 40, 20, 80, 10, 0, &newGameMenu.header, updatePlayerMenuLinks, 2, 0 },
    {
        { menuCpuAllyText, &player1Menu.header, &legendChangeBackDone, updateCpuAllyChoice, 1, drawCpuAllyChoice, canChooseCpuAlly },
        { menuPoolLivesText, &player1Menu.header, &legendChangeBackDone, updatePoolLivesChoice, 1, drawPoolLivesChoice, canPoolTournamentLives },
    }
};

MenuWith2Entries allyMenu = {
    { menuAllyLabel, 30, 20, 165, 10, 0, &tournamentMenu.header, resetAllyMenuLinks, 2, 0 },
    {
        { menuVehicleLabel, &player1Menu.header, &legendChangeBackDone, updateAllyVehicleChoice, 1, drawAllyVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith3Entries deathmatchMenu = {
    { menuDeathmatchText, 30, 20, 81, 10, 0, &newGameMenu.header, updateDeathmatchMenuLinks, 3, 0 },
    {
        { menuWorldLabel, &player1Menu.header, &legendChangeBackDone, updateDeathmatchWorldChoice, 1, drawLevelPreview, 0 },
        { menuCpuCarsText, &player1Menu.header, &legendChangeBackDone, updateCpuCarCountChoice, 1, drawCpuCarCountMenu, 0 },
        { menuCustomLabel, &customDeathmatchMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith4Entries customDeathmatchMenu = {
    { menuDeathmatchCustomText, 30, 20, 81, 10, 0, &deathmatchMenu.header, 0, 4, 0 },
    {
        { menuChosenWorldText, 0, &legendChangeBack, updateDeathmatchWorldRule, 1, drawDeathmatchWorldRule, 0 },
        { menuCpuCarsChosenText, 0, &legendChangeBack, updateCpuSelectionRule, 1, drawCpuSelectionRule, hasConfiguredCpuCars },
        { menuGameEndsWhenText, 0, &legendChangeBack, updateMatchEndLimit, 1, drawMatchEndLimitMenu, 0 },
        { menuMatchCountSuffix, 0, &legendChangeBack, updateMatchEndMode, 1, drawMatchEndMode, 0 },
    }
};

Menu *opponentMenus[7] = {
    &opponent1Menu.header,
    &opponent2Menu.header,
    &opponent3Menu.header,
    &opponent4Menu.header,
    &opponent5Menu.header,
    &opponent6Menu.header,
    &opponent7Menu.header,
};

MenuWith2Entries opponent1Menu = {
    { menuOpponent1Text, 30, 20, 165, 10, 0, &deathmatchMenu.header, linkOpponent1Submenus, 2, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updateOpponentVehicleChoice, 1, drawOpponentVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith2Entries opponent2Menu = {
    { menuOpponent2Text, 30, 20, 165, 10, 0, &deathmatchMenu.header, linkOpponent2Submenus, 2, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updateOpponentVehicleChoice, 1, drawOpponentVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith2Entries opponent3Menu = {
    { menuOpponent3Text, 30, 20, 165, 10, 0, &deathmatchMenu.header, linkOpponent3Submenus, 2, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updateOpponentVehicleChoice, 1, drawOpponentVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith2Entries opponent4Menu = {
    { menuOpponent4Text, 30, 20, 165, 10, 0, &deathmatchMenu.header, linkOpponent4Submenus, 2, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updateOpponentVehicleChoice, 1, drawOpponentVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith2Entries opponent5Menu = {
    { menuOpponent5Text, 30, 20, 165, 10, 0, &deathmatchMenu.header, linkOpponent5Submenus, 2, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updateOpponentVehicleChoice, 1, drawOpponentVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith2Entries opponent6Menu = {
    { menuOpponent6Text, 30, 20, 165, 10, 0, &deathmatchMenu.header, linkOpponent6Submenus, 2, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updateOpponentVehicleChoice, 1, drawOpponentVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith2Entries opponent7Menu = {
    { menuOpponent7Text, 30, 20, 165, 10, 0, &deathmatchMenu.header, linkOpponent7Submenus, 2, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updateOpponentVehicleChoice, 1, drawOpponentVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

Menu *playerVehicleMenus[4] = {
    &player1Menu.header,
    &player2Menu.header,
    &player3Menu.header,
    &player4Menu.header,
};

MenuWith3Entries player1Menu = {
    { menuPlayer1Text, 30, 20, 148, 10, 0, &newGameMenu.header, linkPlayer1Submenus, 3, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updatePlayerVehicleChoice, 1, drawPlayerVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
        { menuPlayerSettingsText, &playerSettingsMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith3Entries player2Menu = {
    { menuPlayer2Text, 30, 20, 148, 10, 0, &newGameMenu.header, linkPlayer2Submenus, 3, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updatePlayerVehicleChoice, 1, drawPlayerVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
        { menuPlayerSettingsText, &playerSettingsMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith3Entries player3Menu = {
    { menuPlayer3Text, 30, 20, 148, 10, 0, &newGameMenu.header, linkPlayer3Submenus, 3, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updatePlayerVehicleChoice, 1, drawPlayerVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
        { menuPlayerSettingsText, &playerSettingsMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith3Entries player4Menu = {
    { menuPlayer4Text, 30, 20, 148, 10, 0, &newGameMenu.header, linkPlayer4Submenus, 3, 0 },
    {
        { menuVehicleLabel, &frontEndExitTarget, &legendChangeBackDone, updatePlayerVehicleChoice, 1, drawPlayerVehicleChoice, 0 },
        { menuInfoLabel, &characterImageMenu.header, &legendSelectBack, 0, 0, 0, 0 },
        { menuPlayerSettingsText, &playerSettingsMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith1Entry characterImageMenu = {
    { 0, 0, -1, 0, 10, 0, 0, showCharacterImage, 1, -1 },
    {
        { menuBlankLabel, 0, 0, 0, 1, 0, 0 },
    }
};

MenuWith4Entries playerSettingsMenu = {
    { menuPlayerSettingsText, 30, 20, 70, 10, 0, 0, restorePlayerSettingsOnBack, 4, 0 },
    {
        { menuAcceptChangesText, 0, &legendAcceptCancelChanges, acceptPlayerSettings, 0, 0, 0 },
        { menuButtonSettingsText, &buttonSettingsMenu.header, &legendSelectCancelChanges, 0, 1, 0, 0 },
        { menuVibrationText, 0, &legendChangeCancelChanges, updateVibrationChoice, 1, drawVibrationChoice, 0 },
        { menuAbbreviatedDisplayText, 0, &legendChangeCancelChanges, updateAbbreviatedDisplayChoice, 1, drawAbbreviatedDisplayChoice, 0 },
    }
};

MenuWith1Entry buttonSettingsMenu = {
    { menuButtonSettingsText, 30, -1, 70, 10, 0, &playerSettingsMenu.header, updateControllerBindingMenu, 1, -1 },
    {
        { menuBlankLabel, 0, &legendEditBindings, 0, 1, drawControllerBindings, 0 },
    }
};

MenuWith2Entries loadGameMenu = {
    { menuLoadGameText, 80, -1, 120, 10, 0, &mainMenu.header, resetCardBlockSelection, 2, 0 },
    {
        { menuMemoryCardText, 0, &legendSelectBack, 0, 0, 0, 0 },
        { menuPasswordText, &passwordMenu.header, &legendSelectBack, 0, 0, 0, 0 },
    }
};

MenuWith1Entry loadCardSlotMenu = {
    { menuMemoryCardText, 30, -1, 70, 10, 0, &loadGameMenu.header, updateCardSlotMenu, 1, -1 },
    {
        { menuBlankLabel, 0, &legendChooseSlot, 0, 1, drawCardBlockMenu, 0 },
    }
};

MenuWith1Entry passwordMenu = {
    { menuPasswordText, 80, -1, 120, 10, 0, &mainMenu.header, updatePasswordMenu, 1, -1 },
    {
        { menuBlankLabel, 0, &legendEnterPassword, 0, 1, drawPasswordButtons, 0 },
    }
};

MenuWith7Entries settingsMenu = {
    { menuSettingsText, 34, 20, 76, 10, 0, &mainMenu.header, updateSettingsMenu, 7, 0 },
    {
        { menuAcceptChangesText, &mainMenu.header, &legendAcceptCancelChanges, acceptMenuSettings, 0, 0, 0 },
        { menuSoundFxVolumeText, 0, &legendAdjustCancelChanges, updateSoundVolumeChoice, 1, drawSoundVolumeBar, 0 },
        { menuMusicVolumeText, 0, &legendAdjustCancelChanges, updateMusicVolumeChoice, 1, drawMusicVolumeBar, 0 },
        { menuAdjustScreenText, &adjustScreenMenu.header, &legendSelectCancelChanges, 0, 0, 0, 0 },
        { menuDitheredDisplayText, 0, &legendChangeCancelChanges, updateDitherChoice, 1, drawDitherChoice, 0 },
        { menuInGameMenuText, 0, &legendChangeCancelChanges, updateInGameMenuChoice, 1, drawInGameMenuChoice, 0 },
        { menuSkipDisplayFramesText, 0, &legendChangeCancelChanges, updateSkipFramesChoice, 1, drawSkipFramesChoice, 0 },
    }
};

MenuWith1Entry adjustScreenMenu = {
    { menuAdjustScreenText, 80, -1, 120, 10, 0, &settingsMenu.header, adjustMenuScreenPosition, 1, -1 },
    {
        { menuBlankLabel, 0, &legendCenterScreenBack, 0, 1, linkMenuLines, 0 },
    }
};

MenuWith1Entry creditsMenu = {
    { 0, 0, -1, 0, 10, 0, &mainMenu.header, showMenuImagePages, 1, -1 },
    {
        { menuBlankLabel, &mainMenu.header, 0, 0, 1, 0, 0 },
    }
};

MenuWith2Entries saveSettingsPromptMenu = {
    { menuSaveSettingsText, 80, -1, 120, 10, 0, 0, chooseCardSaveTarget, 2, 0 },
    {
        { menuYesLabel, &chooseCardBlockMenu.header, &legendSelectBack, 0, 1, drawCardSaveWarnings, canSelectCardSave },
        { menuNoLabel, &frontEndExitTarget, &legendSelectBack, 0, 1, 0, 0 },
    }
};

MenuWith1Entry chooseCardBlockMenu = {
    { menuChooseMemoryCardBlockText, 30, -1, 70, 10, 0, &saveSettingsPromptMenu.header, updateCardSlotMenu, 1, -1 },
    {
        { menuBlankLabel, 0, &legendChooseSlot, 0, 1, drawCardBlockMenu, 0 },
    }
};

MenuWith2Entries overwriteSettingsMenu = {
    { menuOverwriteText, 30, -1, 120, 10, 0, &chooseCardBlockMenu.header, flagUnavailableCardSlot, 2, 0 },
    {
        { menuYesLabel, &savingSettingsMenu.header, &legendSelectBack, 0, 1, drawOverwriteBlockPreview, 0 },
        { menuNoLabel, &chooseCardBlockMenu.header, &legendSelectBack, 0, 1, 0, 0 },
    }
};

MenuWith1Entry savingSettingsMenu = {
    { menuSavingSettingsText, 80, -1, 0, 10, 0, 0, updateCardSaveMenu, 1, -1 },
    {
        { menuBlankLabel, 0, 0, 0, 1, 0, 0 },
    }
};

MenuWith1Entry savedSettingsMenu = {
    { menuSavedSettingsText, 80, -1, 0, 10, 0, 0, 0, 1, -1 },
    {
        { menuBlankLabel, &frontEndExitTarget, &legendContinue, 0, 1, 0, 0 },
    }
};

MenuWith1Entry saveErrorMenu = {
    { menuErrorWhileSavingText, 80, -1, 0, 10, 0, 0, 0, 1, -1 },
    {
        { menuBlankLabel, &saveSettingsPromptMenu.header, &legendContinue, 0, 1, 0, 0 },
    }
};

MenuWith2Entries formatCardPromptMenu = {
    { menuFormatMemoryCardText, 80, -1, 120, 10, 0, &saveSettingsPromptMenu.header, updateCardFormatPrompt, 2, 0 },
    {
        { menuYesLabel, &formattingCardMenu.header, &legendSelectBack, 0, 1, drawUnformattedCardWarning, 0 },
        { menuNoLabel, &saveSettingsPromptMenu.header, &legendSelectBack, 0, 1, 0, 0 },
    }
};

MenuWith1Entry formattingCardMenu = {
    { menuFormattingMemoryCardText, 80, -1, 0, 10, 0, 0, updateCardCheckMenu, 1, -1 },
    {
        { menuBlankLabel, 0, 0, 0, 1, 0, 0 },
    }
};

MenuWith1Entry formattedCardMenu = {
    { menuFormattedMemoryCardText, 80, -1, 0, 10, 0, 0, 0, 1, -1 },
    {
        { menuBlankLabel, &saveSettingsPromptMenu.header, &legendContinue, 0, 1, 0, 0 },
    }
};

MenuWith1Entry formatErrorMenu = {
    { menuErrorWhileFormattingText, 80, -1, 0, 10, 0, 0, 0, 1, -1 },
    {
        { menuBlankLabel, &saveSettingsPromptMenu.header, &legendContinue, 0, 1, 0, 0 },
    }
};

MenuLineSpec menuFrameLines[4] = {
    { 16, 16, 255, 0, 0, 0, 304, 16, 0, 0, 255, 0 },
    { 304, 16, 0, 0, 255, 0, 304, 224, 255, 0, 0, 0 },
    { 304, 224, 255, 0, 0, 0, 16, 224, 0, 0, 255, 0 },
    { 16, 224, 0, 0, 255, 0, 16, 16, 255, 0, 0, 0 },
};

u8 menuCornerPalette[8][3] = {
    { 255, 128, 128 },
    { 255, 192, 128 },
    { 255, 255, 128 },
    { 128, 128, 128 },
    { 128, 171, 255 },
    { 149, 128, 255 },
    { 123, 73, 149 },
    { 64, 64, 64 },
};
