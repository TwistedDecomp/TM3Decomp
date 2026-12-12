#include "cd_playlist.h"
#include "cd_control.h"
#include "vblank.h"
#include "disc_callback.h"

void retryCdAudioCommand(u8 command) {
    while (CdControl(command, 0, 0) == 0) {
        CdInit();
        CdSync(0, 0);
        VSync(0x1E);
    }
}
