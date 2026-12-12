#include "cd_control.h"
#include "vblank.h"
#include "disc_file.h"
#include "cd_read.h"

void readDiscFileWithProgress(DiscFile *file, void *destination, void (*callback)(s32)) {
    u8 readMode[8];
    s32 sectors, retry, remaining, frames, progress;

    readMode[0] = CdlModeSpeed;
    sectors = discFileReadSectors(file->size);
    do {
        retry = 0;
        while (!CdControl(CdlSetloc, (u8 *)&file->location, 0))
            recoverDiscRead();
        if (!CdRead(sectors, destination, readMode[0]))
            retry = 1;
        remaining = sectors;
        progress = 0;
        frames = 0;
        while (!retry && remaining) {
            remaining = CdReadSync(1, 0);
            if (remaining < 0)
                retry = 1;
            else
                progress = 4096 - ((s32)((u32)remaining << 12) / sectors);
            VSync(0);
            ++frames;
            if (callback)
                callback(progress);
            if (frames > DISC_READ_WAIT_LIMIT)
                retry = 1;
        }
        if (retry)
            recoverDiscRead();
    } while (retry);
}
