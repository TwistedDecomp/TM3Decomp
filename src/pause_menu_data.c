#include "common.h"

#define PAUSE_LABEL __attribute__((section(".sdata.pause"), aligned(4)))

char pauseQuitText[] PAUSE_LABEL = "QUIT";
char pauseMusicText[] PAUSE_LABEL = "MUSIC";
char pauseSoundText[] PAUSE_LABEL = "SOUND";
char pauseSplitText[] PAUSE_LABEL = "SPLIT";
char pauseCameraText[] PAUSE_LABEL = "CAMERA";
char pauseResumeText[] PAUSE_LABEL = "RESUME";
char pauseFarText[] PAUSE_LABEL = "FAR";
char pauseMediumText[] PAUSE_LABEL = "MEDIUM";
char pauseCloseText[] PAUSE_LABEL = "CLOSE";
char pauseInCarText[] PAUSE_LABEL = "IN CAR";

extern char pauseYesText[], pauseNoText[];
const char *pauseConfirmChoices[2] PAUSE_LABEL = { pauseYesText, pauseNoText };

char pauseNoText[] PAUSE_LABEL = "NO";
char pauseYesText[] PAUSE_LABEL = "YES";
char pauseConfirmText[] PAUSE_LABEL = "CONFIRM";
char pauseMissingControllerText[] PAUSE_LABEL = "?";
char pauseOptionAdjustGlyph[] PAUSE_LABEL = "j";
char pauseProfileOneGlyph[] PAUSE_LABEL = "a";
char pauseDefaultProfileGlyph[] PAUSE_LABEL = "h";

const char *pauseOptionLabels[6] = {
    pauseResumeText, pauseCameraText, pauseSplitText, pauseSoundText, pauseMusicText, pauseQuitText
};

const char *cameraDistanceLabels[4] = {
    pauseInCarText, pauseCloseText, pauseMediumText, pauseFarText
};

/* Each side maps its pause result to a row or column before exchanging it. */
s8 linkedPauseResults[5][5] = {
    { 0, -2, 0, 5, 0 },
    { -1, -1, -1, 5, 0 },
    { 0, -2, 0, 5, 0 },
    { 5, 5, 5, 5, 0 },
    { 0, 0, 0, 0, 0 },
};
