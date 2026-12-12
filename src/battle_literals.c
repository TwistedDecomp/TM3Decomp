#include "battle_sync_warning.h"
#include "common.h"

#define WORD_ALIGNED __attribute__((aligned(4)))

const s8 vabRepeatedNibbleTail[16] = { 0x07, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77 };
const s8 vabZeroTail[16] = { 0x07 };

#ifndef TM3_OPM17
const char demoPressStartText[] WORD_ALIGNED = "DEMO - PRESS START";
#endif
const char hudDetonateText[] WORD_ALIGNED = "DETONATE";
const char hudNoTargetText[] WORD_ALIGNED = "NO TARGET";
const s8 battleCardSettingsFilename[] WORD_ALIGNED = "BASCUS-94249TM3CFG";

const char prepareToText[] WORD_ALIGNED = "PREPARE TO";
const char battleOpponentFormat[] WORD_ALIGNED = "BATTLE %s";
const char victoryText[] WORD_ALIGNED = "YOU WON TWISTED METAL!";
const char playSinglePlayerText[] WORD_ALIGNED = "PLAY SINGLE PLAYER";
const char onHarderDifficultyText[] WORD_ALIGNED = "ON A HARDER DIFFICULTY";
const char endingMoviesText[] WORD_ALIGNED = "TO SEE ENDING MOVIES";
const char playHarderDifficultyText[] WORD_ALIGNED = "PLAY A HARDER DIFFICULTY";
const char prepareForText[] WORD_ALIGNED = "PREPARE FOR";
const char finalBattleText[] WORD_ALIGNED = "THE FINAL BATTLE";
const char regenerationText[] WORD_ALIGNED = "REGENERATION";
const char activatedText[] WORD_ALIGNED = "ACTIVATED";

const char wonMatchText[] WORD_ALIGNED = "WON THE MATCH!";
const char lostMatchText[] WORD_ALIGNED = "LOST THE MATCH...";
const char playerNumberFormat[] WORD_ALIGNED = "PLAYER %d";
const char singleMatchPrefix[] WORD_ALIGNED = "1 MATCH -";
const char matchCountPrefixFormat[] WORD_ALIGNED = "%d MATCHES -";

const char syncWarningHeading[] WORD_ALIGNED = "GAME OUT OF";
const char timeSyncDetail[] WORD_ALIGNED = "TIME SYNC -";
const char syncWarningAction[] WORD_ALIGNED = "INVALIDATING";
const BattleSyncWarning timeSyncWarning = { { syncWarningHeading, timeSyncDetail, syncWarningAction } };
const char randomSyncDetail[] WORD_ALIGNED = "RANDOM SYNC -";
const BattleSyncWarning randomSyncWarning = { { syncWarningHeading, randomSyncDetail, syncWarningAction } };

const char allyKilledText[] WORD_ALIGNED = "CPU ALLY WAS KILLED";
const char livesLeftFormat[] WORD_ALIGNED = "%d LIVES LEFT";
const char oneLifeLeftText[] WORD_ALIGNED = "1 LIFE LEFT";
const char noLivesLeftText[] WORD_ALIGNED = "NO LIVES LEFT";
const char playerLostMatchText[] WORD_ALIGNED = "YOU LOST THE MATCH";
const char primevalExecutableMessage[] WORD_ALIGNED = "SECRET MESSAGE IN THE EXECUTABLE -> KICK PRIMEVAL'S ASS!";

const u8 uppercaseHexDigits[] WORD_ALIGNED = "0123456789ABCDEF";
const u8 lowercaseHexDigits[] WORD_ALIGNED = "0123456789abcdef";
