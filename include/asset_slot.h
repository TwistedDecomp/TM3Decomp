#ifndef TM3_ASSET_SLOT_H
#define TM3_ASSET_SLOT_H

#include "common.h"

enum {
    CAR_DRIVE_SETTINGS,
    CAR_MODEL_HIGH,
    CAR_MODEL_MEDIUM,
    CAR_MODEL_LOW,
    CAR_TEXTURE,
    CAR_SOUND_BANK,
    CAR_SECTION_COUNT
};

typedef struct {
    s32 offsets[CAR_SECTION_COUNT];
} CarAssetHeader;

enum { CAR_ASSET_SLOT_COUNT = 16 };
typedef struct {
    s32 character;
    CarAssetHeader *car;
} CarAssetSlot;

/* Retail uses the same cursor to collect distinct keys and later fill the slots. */
#define carAssetSlotIndex D_80089C5C
#define carAssetSlots D_8008A210
extern s32 carAssetSlotIndex;

void relocateCarModelTextures(CarAssetHeader *asset, u16 oldX, u16 oldY, u16 x, u16 y);

typedef struct {
    u32 x, y;
} CarTextureOrigin;

extern CarTextureOrigin carTextureOrigins[16];
extern CarAssetSlot carAssetSlots[CAR_ASSET_SLOT_COUNT];

u8 *getAssetSection(s32 character, s32 section);

#endif
