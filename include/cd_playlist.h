#ifndef TM3_CD_PLAYLIST_H
#define TM3_CD_PLAYLIST_H

#include "cd_location.h"

typedef struct {
    s32 track;
#ifdef TM3_OPM17
    s32 volume;
#endif
    CdlLOC start;
    CdlLOC end;
} CdTrackRange;

typedef struct {
    CdTrackRange ranges[2];
    s32 count;
    s32 current;
} CdPlaylist;

extern CdPlaylist cdAudioPlaylist;
/* Location zero holds the lead-out. Valid BCD track numbers are 1 through 99. */
enum { CD_TOC_LOCATIONS = 100 };
extern CdlLOC cdTrackTable[CD_TOC_LOCATIONS];

void loadCdTrackTable(void);
s32 getCdAudioTrackCount(void);
void retryCdAudioCommand(u8 command);
void resumeCdAudio(void);
void pauseCdAudio(void);
s32 playCdAudioFromSector(s32 sector);
s32 startCdAudioRange(s32 firstSector, s32 lastSector);
#ifdef TM3_OPM17
void playCdTrackList(s32 count, ...);
#else
void playCdTrackList(s32 count, void (*callback)(s32), ...);
#endif
void restoreMusicMixVolume(s32 index);
void setIntroTrackMixVolume(s32 index);

#endif
