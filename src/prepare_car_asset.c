#include "disc_file.h"
#include "gpu_image.h"
#include "asset_slot.h"
#include "spu_voice.h"
#include "vehicle_health.h"

s32 carAssetSlotIndex = 0;

s32 prepareCarAsset(void *data, s32 fileSize) {
    CarAssetHeader *asset = data;
    s32 *offsets = asset->offsets;
    CarAssetSlot *slots = carAssetSlots;
    s32 index = carAssetSlotIndex;
    u32 x, y;
    VramImageHeader *image;
    DriveSettings *settings;

    slots[index].car = asset;
    image = (VramImageHeader *)((u8 *)asset + offsets[CAR_TEXTURE]);
    x = carTextureOrigins[index].x;
    y = carTextureOrigins[index].y;
    relocateCarModelTextures(asset, image->x, image->y, (u16)x, (u16)y);
    image->x = x;
    image->y = y;
    uploadVramImage(image);
    carAssetSlotIndex++;
    settings = (DriveSettings *)((u8 *)asset + offsets[CAR_DRIVE_SETTINGS]);
    settings->firstSoundSample = appendSoundBank((u8 *)asset + offsets[CAR_SOUND_BANK]);
    return offsets[CAR_TEXTURE];
}
