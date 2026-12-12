#include "cd_control.h"
#include "disc_file.h"
#include "cd_read.h"

void startDiscFileRead(DiscFile *file, void *buffer) {
    u8 readMode[8];
    s32 retry;
    readMode[0] = CdlModeSpeed;
    do {
        retry = 0;
        while (CdControl(CdlSetloc, (u8 *)&file->location, 0) == 0) {
            recoverDiscRead();
        }
        if (CdRead(discFileReadSectors(file->size), buffer, readMode[0]) == 0) {
            recoverDiscRead();
            retry = 1;
        }
    } while (retry);
    discReadPollCount = 0;
}
