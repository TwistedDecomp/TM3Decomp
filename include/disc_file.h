#ifndef TM3_DISC_FILE_H
#define TM3_DISC_FILE_H

#include "cd_location.h"

typedef struct {
    CdlLOC location;
    u32 size;
} DiscFile;

enum {
    DISC_MOVIE_OVERLAY, DISC_TITLE_IMAGE, DISC_LEGAL_IMAGE,
    DISC_GAME_SOUND_BANK,
    DISC_MENU_SOUND_BANK,
    DISC_LEVEL_PREVIEW,
    DISC_FIRST_CAR = 36,
    DISC_FIRST_WORLD_IMAGE = DISC_FIRST_CAR + 16,
    DISC_FIRST_TERRAIN = DISC_FIRST_WORLD_IMAGE + 11,
#ifdef TM3_OPM17
    DISC_FILE_COUNT = 93
#else
    DISC_FILE_COUNT = 90
#endif
};

extern DiscFile discFiles[DISC_FILE_COUNT];
extern s32 loadingFileSize, loadedFileBytes, totalLoadingBytes;

/* Returns the number of leading bytes to keep at the load address. */
typedef s32 (*DiscAssetLoader)(void *data, s32 fileSize);
s32 prepareSoundBankAsset(void *data, s32 fileSize);
s32 prepareCarAsset(void *data, s32 fileSize);
s32 prepareWorldImagePack(void *data, s32 fileSize);
s32 prepareTerrain(void *data, s32 fileSize);
s32 prepareLevelPreview(void *data, s32 fileSize);

enum { DISC_READ_WAIT_LIMIT = 480 };

/* Retail requests one more sector when the file size is an exact multiple of 2048. */
static inline s32 discFileReadSectors(u32 bytes) {
    return (bytes + 2048u) >> 11;
}

#define discReadPollCount D_800D1E08
extern u32 discReadPollCount;

void initializeDiscDrive(void);
void recoverDiscRead(void);
void setDiscDoubleSpeed(void);
void startDiscFileRead(DiscFile *file, void *buffer);
s32 pollDiscFileRead(DiscFile *file, void *buffer);
void readDiscFileWithProgress(DiscFile *file, void *destination, void (*progressCallback)(s32));
void drawLoadingProgress(s32 fileProgress);

#endif
