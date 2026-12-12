/* Word-aligned menu literals in file order. The controller legend tables also
 * point directly at individual prompt strings inside this pool. */

#define WORD_ALIGNED __attribute__((aligned(4)))

/* Level names */
const char menuNorthPoleText[] WORD_ALIGNED = "NORTH POLE";
const char menuHangar18Text[] WORD_ALIGNED = "HANGAR 18";
const char menuWashingtonText[] WORD_ALIGNED = "WASHINGTON";
const char menuHollywoodText[] WORD_ALIGNED = "HOLLYWOOD";

/* Vehicle names */
const char menuPrimevalText[] WORD_ALIGNED = "PRIMEVAL";
const char menuDarksideText[] WORD_ALIGNED = "DARKSIDE";
const char menuSweetToothText[] WORD_ALIGNED = "SWEET TOOTH";
const char menuRoadkillText[] WORD_ALIGNED = "ROADKILL";
const char menuHammerheadText[] WORD_ALIGNED = "HAMMERHEAD";
const char menuMrGrimmText[] WORD_ALIGNED = "MR. GRIMM";
const char menuFlowerPowerText[] WORD_ALIGNED = "FLOWER POWER";
const char menuFirestarterText[] WORD_ALIGNED = "FIRESTARTER";
const char menuClubKidText[] WORD_ALIGNED = "CLUB KID";

/* Difficulty, game types and progression */
const char menuPureLunacyText[] WORD_ALIGNED = "PURE LUNACY";
const char menuTwistedMetalText[] WORD_ALIGNED = "TWISTED METAL";
const char menuCreamPuffText[] WORD_ALIGNED = "CREAM PUFF";
const char menuDeathmatchText[] WORD_ALIGNED = "DEATHMATCH";
const char menuTournamentText[] WORD_ALIGNED = "TOURNAMENT";
const char menuAdvancesText[] WORD_ALIGNED = "ADVANCES";
const char menuOnceByThePlayerText[] WORD_ALIGNED = "ONCE BY THE PLAYER";
const char menuEveryWorldText[] WORD_ALIGNED = "EVERY WORLD";
const char menuOnlyOnceText[] WORD_ALIGNED = "ONLY ONCE";

/* Controller bindings and prompts */
const char menuLookBackText[] WORD_ALIGNED = "LOOK BACK";
const char menuUseSelectedWeaponText[] WORD_ALIGNED = "USE SELECTED WEAPON";
const char menuMachineGunsText[] WORD_ALIGNED = "MACHINE GUNS";
const char menuWeaponSelectDownText[] WORD_ALIGNED = "WEAPON SELECT DOWN";
const char menuWeaponSelectUpText[] WORD_ALIGNED = "WEAPON SELECT UP";
const char menuEmergencyBrakeText[] WORD_ALIGNED = "EMERGENCY BRAKE";
const char menuSteerRightText[] WORD_ALIGNED = "STEER RIGHT";
const char menuSteerLeftText[] WORD_ALIGNED = "STEER LEFT";
const char menuToContinueText[] WORD_ALIGNED = "TO CONTINUE";
const char menuGameOverText[] WORD_ALIGNED = "GAME OVER";
const char menuCancelChangesText[] WORD_ALIGNED = "CANCEL CHANGES";
const char menuAcceptChangesText[] WORD_ALIGNED = "ACCEPT CHANGES";
const char menuContinueText[] WORD_ALIGNED = "CONTINUE";
const char menuHitAButtonToAddText[] WORD_ALIGNED = "HIT A BUTTON TO ADD";
const char menuEnterPasswordText[] WORD_ALIGNED = "ENTER PASSWORD";
const char menuCenterScreenText[] WORD_ALIGNED = "CENTER SCREEN";

/* Main menu and multiplayer setup */
const char menuSettingsText[] WORD_ALIGNED = "SETTINGS";
const char menuPasswordText[] WORD_ALIGNED = "PASSWORD";
const char menuNewGameText[] WORD_ALIGNED = "NEW GAME";
const char menuWaitingForOtherConsoleText[] WORD_ALIGNED = "WAITING FOR OTHER CONSOLE";
const char menuLinkedGameText[] WORD_ALIGNED = "LINKED GAME?";
const char menuDifficultyText[] WORD_ALIGNED = "DIFFICULTY";
const char menuGameTypeText[] WORD_ALIGNED = "GAME TYPE";
const char menuPoolLivesText[] WORD_ALIGNED = "POOL LIVES";
const char menuCpuAllyText[] WORD_ALIGNED = "CPU ALLY";
const char menuCpuCarsText[] WORD_ALIGNED = "CPU CARS";
const char menuMatchCountSuffix[] WORD_ALIGNED = "      MATCHES ARE";
const char menuGameEndsWhenText[] WORD_ALIGNED = "GAME ENDS WHEN";
const char menuCpuCarsChosenText[] WORD_ALIGNED = "CPU CARS CHOSEN";
const char menuChosenWorldText[] WORD_ALIGNED = "CHOSEN WORLD";
const char menuDeathmatchCustomText[] WORD_ALIGNED = "DEATHMATCH CUSTOM";
const char menuOpponent1Text[] WORD_ALIGNED = "OPPONENT 1";
const char menuOpponent2Text[] WORD_ALIGNED = "OPPONENT 2";
const char menuOpponent3Text[] WORD_ALIGNED = "OPPONENT 3";
const char menuOpponent4Text[] WORD_ALIGNED = "OPPONENT 4";
const char menuOpponent5Text[] WORD_ALIGNED = "OPPONENT 5";
const char menuOpponent6Text[] WORD_ALIGNED = "OPPONENT 6";
const char menuOpponent7Text[] WORD_ALIGNED = "OPPONENT 7";

/* Player and display settings */
const char menuPlayerSettingsText[] WORD_ALIGNED = "PLAYER SETTINGS";
const char menuPlayer1Text[] WORD_ALIGNED = "PLAYER 1";
const char menuPlayer2Text[] WORD_ALIGNED = "PLAYER 2";
const char menuPlayer3Text[] WORD_ALIGNED = "PLAYER 3";
const char menuPlayer4Text[] WORD_ALIGNED = "PLAYER 4";
const char menuAbbreviatedDisplayText[] WORD_ALIGNED = "ABBREVIATED DISPLAY";
const char menuVibrationText[] WORD_ALIGNED = "VIBRATION";
const char menuButtonSettingsText[] WORD_ALIGNED = "BUTTON SETTINGS";
const char menuMemoryCardText[] WORD_ALIGNED = "MEMORY CARD";
const char menuLoadGameText[] WORD_ALIGNED = "LOAD GAME";
const char menuSkipDisplayFramesText[] WORD_ALIGNED = "SKIP DISPLAY FRAMES";
const char menuInGameMenuText[] WORD_ALIGNED = "IN-GAME MENU";
const char menuDitheredDisplayText[] WORD_ALIGNED = "DITHERED DISPLAY";
const char menuAdjustScreenText[] WORD_ALIGNED = "ADJUST SCREEN";
const char menuMusicVolumeText[] WORD_ALIGNED = "MUSIC VOLUME";
const char menuSoundFxVolumeText[] WORD_ALIGNED = "SOUND FX VOLUME";

/* Memory-card menus and status */
const char menuSaveSettingsText[] WORD_ALIGNED = "SAVE SETTINGS?";
const char menuChooseMemoryCardBlockText[] WORD_ALIGNED = "CHOOSE MEMORY CARD BLOCK";
const char menuOverwriteText[] WORD_ALIGNED = "OVERWRITE?";
const char menuSavingSettingsText[] WORD_ALIGNED = "SAVING SETTINGS";
const char menuSavedSettingsText[] WORD_ALIGNED = "SAVED SETTINGS";
const char menuErrorWhileSavingText[] WORD_ALIGNED = "ERROR WHILE SAVING";
const char menuFormatMemoryCardText[] WORD_ALIGNED = "FORMAT MEMORY CARD?";
const char menuFormattingMemoryCardText[] WORD_ALIGNED = "FORMATTING MEMORY CARD";
const char menuFormattedMemoryCardText[] WORD_ALIGNED = "FORMATTED MEMORY CARD";
const char menuErrorWhileFormattingText[] WORD_ALIGNED = "ERROR WHILE FORMATTING";
const char cardSettingsFilename[] WORD_ALIGNED = "BASCUS-94249TM3CFG";
const char menuNoControllerText[] WORD_ALIGNED = "NO CONTROLLER";
const char menuNoMemoryCardInMemoryCardSlot1Text[] WORD_ALIGNED = ">> NO MEMORY CARD IN MEMORY CARD SLOT 1 <<";
const char menuPleaseInsertAMemoryCardText[] WORD_ALIGNED = ">> PLEASE INSERT A MEMORY CARD <<";
const char menuMemoryCardFullDeleteAFileText[] WORD_ALIGNED = ">> MEMORY CARD FULL - DELETE A FILE <<";
const char menuInTheHardwareMemoryCardManagerText[] WORD_ALIGNED = ">> IN THE HARDWARE MEMORY CARD MANAGER <<";
const char menuMemoryCardIsUnformattedText[] WORD_ALIGNED = ">> MEMORY CARD IS UNFORMATTED <<";
const char menuEmptyMemoryCardBlockText[] WORD_ALIGNED = ">> EMPTY MEMORY CARD BLOCK <<";
const char cardBlockNotReadText[] WORD_ALIGNED = ">> MEMORY CARD BLOCK NOT READ YET <<";
const char menuInsufficientFreeBlocksText[] WORD_ALIGNED = ">> INSUFFICIENT FREE BLOCKS <<";
const char cardSettingsTitle[] WORD_ALIGNED = "Twisted Metal 3 settings";
const char menuMemoryCardInMemoryText[] WORD_ALIGNED = "MEMORY CARD IN MEMORY";
const char menuCardSlot1IsUnformattedText[] WORD_ALIGNED = "CARD SLOT 1 IS UNFORMATTED";
const char menuInfiniteText[] WORD_ALIGNED = "INFINITE";
