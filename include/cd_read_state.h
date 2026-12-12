#ifndef TM3_CD_READ_STATE_H
#define TM3_CD_READ_STATE_H

#include "interrupt_callbacks.h"
#include "cd_read.h"

typedef struct {
    s32 requestedSectors;
    u32 *buffer;
    u32 *destination;
    s32 mode;
    s32 wordsPerSector;
    s32 sectorsRemaining;
    s32 lastProgressFrame;
    s32 startFrame;
    s32 sectorNumber;
    DiscCallback savedSyncCallback;
    DiscCallback savedReadyCallback;
    InterruptHandler savedDmaCallback;
    u32 flags;
    u8 *result;
} CdReadState;

extern CdReadState cdReadState;
/* The ready callback and mode exchange read the shared state on each access. */
extern volatile CdReadState cdReadInterruptState;

extern DiscCallback cdReadCallback;
void handleCdReadReady(u8 status, u8 *result);
void advanceCdReadSector(void);
s32 cd_read_retry(s32 retry);

#endif
