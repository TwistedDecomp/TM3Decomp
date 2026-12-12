#include "cd_playlist.h"
#include "vblank.h"
#include "disc_callback.h"
#include "cd_control.h"

s32 cdAudioTrackCount = -1;

extern s32 CdGetToc(CdlLOC *positions);

void loadCdTrackTable(void)
{
    if (cdAudioTrackCount < 0) {
        CdControl(CdlStop, 0, 0);
        CdReadyCallback(0);
        do {
            cdAudioTrackCount = CdGetToc(cdTrackTable);
            if (cdAudioTrackCount >= 0) {
                break;
            }
            CdInit();
            VSync(0x1E);
        } while (1);
    }
}

s32 getCdAudioTrackCount(void) {
    return cdAudioTrackCount - 1;
}
