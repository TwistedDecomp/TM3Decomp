#include "disc_file.h"
#include "cd_read.h"

s32 pollDiscFileRead(DiscFile *file, void *buffer) {
    s32 status = CdReadSync(1, 0);
    u32 polls = discReadPollCount + 1;
    s32 retry = polls > DISC_READ_WAIT_LIMIT;
    s32 complete;

    discReadPollCount = polls;
    if (status < 0) {
        retry = 1;
    }
    complete = (status == 0);
    if (retry) {
        recoverDiscRead();
        startDiscFileRead(file, buffer);
        complete = 0;
    }
    return complete;
}
