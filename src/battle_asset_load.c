#include "heap_block.h"
#include "cheat_codes.h"
#include "asset_slot.h"
#include "battle_state.h"
#include "disc_file.h"
#include "gpu_environment.h"

typedef struct {
    DiscFile *file;
    DiscAssetLoader prepare;
} LoadRequest;

s32 menuSoundBankLoaded = 0;
s32 gameSoundBankLoaded = 0;
/* PsyQ uses GP-relative accesses here with these tentative declarations. */
s32 carAssetSlotIndex;
s32 loadingFileSize, loadedFileBytes, totalLoadingBytes;
extern void resetToBaseSoundBank(void);

/*
 * Load everything the next screen needs from disc: the menu or game sound
 * bank if the other one is resident, each distinct car in the roster, the
 * world image and terrain, and the level preview on the menu path. The files
 * share a load buffer. Each preparation callback returns the bytes to keep
 * before the next read. The loading bar uses the original file sizes.
 */
void loadBattleAssets(void) {
    DrawEnvironment draw;
    DisplayEnv display;
    LoadRequest requests[32];
    BattleState *battle, *roster;
    s32 requestCount;
    u8 *destination;
    s32 requestIndex;
    s32 slot, limit, i, j, world;

    SetDefDrawEnv(&draw, 0, 0, 320, 240);
    SetDefDispEnv(&display, 0, 0, 320, 240);
    battle = &gBattleState;
    display.screen.x = battle->options.screenX;
    display.screen.y = battle->options.screenY;
    display.screen.width = 256;
    display.screen.height = 256;
    PutDispEnv(&display);
    requestIndex = -1;
    PutDrawEnv(&draw);

    if (battle->battleMode == 2) {
        if (!menuSoundBankLoaded) {
            menuSoundBankLoaded = 1;
            gameSoundBankLoaded = 0;
            requests[++requestIndex].file = &discFiles[DISC_MENU_SOUND_BANK];
            requests[requestIndex].prepare = prepareSoundBankAsset;
        }
    } else if (!gameSoundBankLoaded) {
        gameSoundBankLoaded = 1;
        menuSoundBankLoaded = 0;
        requests[++requestIndex].file = &discFiles[DISC_GAME_SOUND_BANK];
        requests[requestIndex].prepare = prepareSoundBankAsset;
    }

    resetToBaseSoundBank();
    carAssetSlotIndex = 0;
    roster = &gBattleState;
    /* Include the optional car immediately following the active roster. */
    if (roster->rosterCount < CAR_ASSET_SLOT_COUNT && (u32)roster->characters[roster->rosterCount] < CAR_ASSET_SLOT_COUNT)
        limit = roster->rosterCount + 1;
    else
        limit = gBattleState.rosterCount;
    for (slot = 0; slot < limit; ++slot) {
        for (j = 0; j < carAssetSlotIndex; ++j)
            if (carAssetSlots[j].character == gBattleState.characters[slot])
                break;
        if (j >= carAssetSlotIndex) {
            carAssetSlots[carAssetSlotIndex].character = gBattleState.characters[slot];
            carAssetSlots[carAssetSlotIndex].car = 0;
            ++carAssetSlotIndex;
            requests[++requestIndex].file = &discFiles[DISC_FIRST_CAR + gBattleState.characters[slot]];
            requests[requestIndex].prepare = prepareCarAsset;
        }
    }
    while (carAssetSlotIndex < CAR_ASSET_SLOT_COUNT) {
        carAssetSlots[carAssetSlotIndex].character = -1;
        carAssetSlots[carAssetSlotIndex++].car = 0;
    }
    carAssetSlotIndex = 0;

    world = 8;
    if (gBattleState.battleMode != 2) {
        world = gBattleState.level;
        if (gBattleState.eliminationMode == 1)
            for (i = CHEAT_MENU_ARENA; i <= CHEAT_WAREHOUSE_ARENA; ++i)
                if (isCheatEnabled(i))
                    world = 8 + i;
    }
    requests[++requestIndex].file = &discFiles[DISC_FIRST_WORLD_IMAGE + world];
    requests[requestIndex].prepare = prepareWorldImagePack;
    requests[++requestIndex].file = &discFiles[DISC_FIRST_TERRAIN + world];
    requests[requestIndex].prepare = prepareTerrain;
    if (gBattleState.battleMode == 2) {
        requests[++requestIndex].file = &discFiles[DISC_LEVEL_PREVIEW];
        requests[requestIndex].prepare = prepareLevelPreview;
    }

    requestCount = requestIndex + 1;
    totalLoadingBytes = 0;
    for (requestIndex = 0; requestIndex < requestCount; ++requestIndex)
        totalLoadingBytes += requests[requestIndex].file->size;
    loadedFileBytes = 0;
    loadingFileSize = 0;
    destination = getAlignedAssetLoadBase();
    /* A loader may retain only the prefix of the file it just read. */
    for (requestIndex = 0; requestIndex < requestCount; ++requestIndex) {
        loadedFileBytes += loadingFileSize;
        loadingFileSize = requests[requestIndex].file->size;
        readDiscFileWithProgress(requests[requestIndex].file, destination, drawLoadingProgress);
        if (requests[requestIndex].prepare) {
            s32 retained = requests[requestIndex].prepare(destination, requests[requestIndex].file->size);
            destination += retained;
        } else {
            destination += requests[requestIndex].file->size;
        }
        alignAddressToWord(&destination);
    }
    setGameHeapStart(destination);
}
