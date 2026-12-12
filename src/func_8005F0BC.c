#include "cd_read_state.h"
#include "cd_control.h"
#include "vblank.h"
#include "interrupt_callbacks.h"
#include "cd_read.h"
#include "cd_location.h"
#include "cd_sector.h"

extern DiscCallback cdReadCallback;
void handleCdReadReady(u8 status, u8 *result);
void advanceCdReadSector(void);
s32 cd_read_retry(s32 retry);

extern void puts(char *);
extern char D_800891B0[];
extern s32 CdDataSync(s32 mode);

void handleCdReadReady(u8 status, u8 *result) {
    struct {
        CdlLOC location;
        u32 remaining[2];
    } header;
    s32 frame;

    cdReadInterruptState.result = result;
    if (status == 1) {
        if (cdReadInterruptState.sectorsRemaining > 0) {
            if (cdReadInterruptState.wordsPerSector == 512) {
                if (cdReadInterruptState.flags & 1) {
                    CdDataCallback(0);
                    CdGetSector2(&header, 3);
                    CdDataSync(0);
                    CdDataCallback(advanceCdReadSector);
                } else {
                    CdGetSector(&header, 3);
                }
                if (CdPosToInt(&header.location) != cdReadInterruptState.sectorNumber) {
                    puts(D_800891B0);
                    cdReadInterruptState.sectorsRemaining = -1;
                }
            }
            if (cdReadInterruptState.flags & 1) {
                CdGetSector2(cdReadInterruptState.destination, cdReadInterruptState.wordsPerSector);
            } else {
                CdGetSector(cdReadInterruptState.destination, cdReadInterruptState.wordsPerSector);
                cdReadInterruptState.destination += cdReadInterruptState.wordsPerSector;
                cdReadInterruptState.sectorsRemaining--;
                cdReadInterruptState.sectorNumber++;
            }
        }
    } else {
        cdReadInterruptState.sectorsRemaining = -1;
    }

    cdReadInterruptState.lastProgressFrame = VSync(-1);
    if (cdReadInterruptState.sectorsRemaining < 0)
        cd_read_retry(1);

    frame = VSync(-1);
    if ((s32)((u32)cdReadInterruptState.startFrame + 1200) < frame)
        cdReadInterruptState.sectorsRemaining = -1;
    if (cdReadInterruptState.sectorsRemaining != 0) {
        frame = VSync(-1);
        if ((s32)((u32)cdReadInterruptState.startFrame + 1200) >= frame)
            return;
    }

    CdSyncCallback(cdReadInterruptState.savedSyncCallback);
    CdReadyCallback(cdReadInterruptState.savedReadyCallback);
    if (cdReadInterruptState.flags & 1)
        CdDataCallback(cdReadInterruptState.savedDmaCallback);
    CdControlF(CdlPause, 0);
    if (cdReadCallback)
        cdReadCallback(cdReadInterruptState.sectorsRemaining == 0 ? 2 : 5, result);
}
