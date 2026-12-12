#include "cd_playlist.h"
#include "cd_control.h"


void resumeCdAudio(void) {
    retryCdAudioCommand(CdlPlay);
}
