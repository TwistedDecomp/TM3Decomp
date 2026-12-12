#include "cd_playlist.h"
#include "cd_control.h"


void pauseCdAudio(void) {
    retryCdAudioCommand(CdlPause);
}
