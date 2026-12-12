#include "common.h"

#define HUD_DATA __attribute__((section(".sdata.hudlabels"), aligned(4)))
#define SUMMARY __attribute__((section(".sdata.summary"), aligned(4)))

char hudReplayLabel[] HUD_DATA = "REPLAY";
#ifdef TM3_OPM17
const char demoPressStartText[] HUD_DATA = "DEMO";
#endif
char hudValueFormat[] HUD_DATA = "%d";
char hudSpaceText[] HUD_DATA = " ";
char hudStringFormat[] HUD_DATA = "%s";
char hudEmptyText[] HUD_DATA = "EMPTY";
char summaryYouText[] SUMMARY = "YOU";
char summaryYouAllText[] SUMMARY = "YOU ALL";
char summaryWonText[] SUMMARY = "WON";
char summaryLostText[] SUMMARY = "LOST";
char summaryCountFormat[] SUMMARY = "%d";
