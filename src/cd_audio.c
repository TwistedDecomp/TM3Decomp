#include "cd_control.h"
#include "vblank.h"
#include "disc_callback.h"
#include "cd_playlist.h"
#include "cd_location.h"
#ifdef TM3_OPM17
#include "spu_voice.h"
#endif

s32 cdAudioTrackCount; /* Initialized by the CD track-table reader. */

s32 cdTrackStartSector = 0;
s32 cdTrackEndSector = 0;
s32 cdCurrentSector = 0;

#ifndef TM3_OPM17
void (*cdTrackChangeCallback)(s32) = 0;
#endif
s32 cdAudioMuted = 0;

s32 playCdAudioFromSector(s32 sector) {
    CdlLOC position;

    CdIntToPos(sector, &position);
    CdControl(CdlMute, 0, 0);
    cdAudioMuted = 1;
    if (CdControl(CdlPlay, (u8 *)&position, 0) != 1) {
        CdControl(CdlDemute, 0, 0);
        cdAudioMuted = 0;
        return -1;
    }
    cdCurrentSector = sector;
    return 0;
}

/* pollCdInterrupt zero-fills the ready result to eight bytes. */
typedef struct {
    u8 status, trackBcd, unused02, minuteBcd, secondAndFlags;
    u8 unused05[3];
} CdAudioReport;

void handleCdAudioInterrupt(u8 interrupt, u8 *result) {
    const CdAudioReport *report = (const CdAudioReport *)result;
    s32 track, currentTrack;
    CdlLOC position;

    if (interrupt != 1 && interrupt != 4) {
        goto restart;
    }
    if (cdAudioMuted) {
        CdControl(CdlDemute, 0, 0);
        cdAudioMuted = 0;
    }

    if (!(report->secondAndFlags & 0x80)) {
        track = (report->trackBcd >> 4) * 10 + (report->trackBcd & 15);
        position.minute = report->minuteBcd;
        position.second = report->secondAndFlags;
        position.sector = 0;
        cdCurrentSector = CdPosToInt(&position);
    } else {
        track = cdAudioPlaylist.ranges[cdAudioPlaylist.current].track;
    }
    currentTrack = cdAudioPlaylist.ranges[cdAudioPlaylist.current].track;
    if (track == currentTrack || track == currentTrack - 1) {
        s32 sector = cdCurrentSector;
        if (cdTrackEndSector >= sector && sector >= cdTrackStartSector) {
            return;
        }
    }

    cdAudioPlaylist.current++;
    if (cdAudioPlaylist.current >= cdAudioPlaylist.count) {
        cdAudioPlaylist.current = cdAudioPlaylist.count - 1;
    }
    cdTrackStartSector = CdPosToInt(&cdAudioPlaylist.ranges[cdAudioPlaylist.current].start);
    cdTrackEndSector = CdPosToInt(&cdAudioPlaylist.ranges[cdAudioPlaylist.current].end);
    cdCurrentSector = cdTrackStartSector;
#ifdef TM3_OPM17
    setCdMixVolume(cdAudioPlaylist.ranges[cdAudioPlaylist.current].volume);
#else
    if (cdTrackChangeCallback) {
        cdTrackChangeCallback(cdAudioPlaylist.current);
    }
#endif
    playCdAudioFromSector(cdTrackStartSector);
    return;

restart:
#ifndef TM3_OPM17
    if (cdTrackChangeCallback) {
        cdTrackChangeCallback(cdAudioPlaylist.current);
    }
#endif
    while (playCdAudioFromSector(cdTrackStartSector) != 0) {
    }
}

s32 startCdAudioRange(s32 firstSector, s32 lastSector) {
    u8 buf[8];
    s32 delay;

    cdTrackEndSector = lastSector;
    cdTrackStartSector = firstSector;
    cdCurrentSector = firstSector;
    buf[0] = 5;
    CdControl(CdlMute, 0, 0);

    delay = 4;
    do {
        VSync(delay);
        if (CdControlB(CdlSetmode, buf, 0) != 0) {
            break;
        }
        CdInit();
        CdSync(0, 0);
        delay = 0x1E;
    } while (1);

    CdReadyCallback(handleCdAudioInterrupt);
    playCdAudioFromSector(cdTrackStartSector);
    return 0;
}

static inline s32 decodeBcd(s32 value) {
    return (value / 16) * 10 + value % 16;
}

static inline s32 encodeBcd(s32 value) {
    return (value / 10) * 16 + value % 10;
}

typedef char *va_list;
#define va_start(ap, last) ((ap) = (char *)(&(last) + 1))
#define va_word_size(type) ((sizeof(type) + 3) & ~3U)
#define va_arg(ap, type) (*(type *)(((ap) += va_word_size(type)) - va_word_size(type)))

#ifdef TM3_OPM17
void playCdTrackList(s32 count, ...) {
#else
void playCdTrackList(s32 count, void (*callback)(s32), ...) {
#endif
    va_list tracks;
    s32 i;
    s32 firstSector, lastSector;

#ifdef TM3_OPM17
    va_start(tracks, count);
#else
    va_start(tracks, callback);
    cdTrackChangeCallback = callback;
#endif
    CdControl(CdlStop, 0, 0);
    CdReadyCallback(0);
    if (cdAudioTrackCount - 1 <= 0) {
        return;
    }

    cdAudioPlaylist.count = count;
    cdAudioPlaylist.current = 0;

    for (i = 0; i < cdAudioPlaylist.count; i++) {
        s32 track = va_arg(tracks, s32) + 2;
#ifdef TM3_OPM17
        s32 volume = va_arg(tracks, s32);
#endif
        s32 seconds;
        CdTrackRange *range = &cdAudioPlaylist.ranges[i];

        range->track = track;
#ifdef TM3_OPM17
        range->volume = volume;
#endif
        range->start = cdTrackTable[track % (cdAudioTrackCount + 1)];
        range->end = cdTrackTable[(track + 1) % (cdAudioTrackCount + 1)];

        seconds = range->start.second;
        seconds = decodeBcd(seconds);
        if (seconds == 0) {
            s32 minutes = range->start.minute;
            seconds = 60;
            minutes = decodeBcd(minutes);
            range->start.minute = encodeBcd(minutes - 1);
        }
        range->start.second = encodeBcd(seconds - 1);
    }

#ifdef TM3_OPM17
    setCdMixVolume(cdAudioPlaylist.ranges[cdAudioPlaylist.current].volume);
#else
    if (cdTrackChangeCallback) {
        cdTrackChangeCallback(cdAudioPlaylist.current);
    }
#endif
    firstSector = CdPosToInt(&cdAudioPlaylist.ranges[cdAudioPlaylist.current].start);
    lastSector = CdPosToInt(&cdAudioPlaylist.ranges[cdAudioPlaylist.current].end);
    startCdAudioRange(firstSector, lastSector);
}
