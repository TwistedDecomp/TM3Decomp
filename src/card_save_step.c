#include "menu_battle_settings.h"
#include "psyq_memory.h"
#include "card_icon.h"
#include "card_state.h"
#include "card_title.h"
#include "card_settings.h"
#include "card_transfer.h"
#include "heap_block.h"

extern const char cardSettingsFilename[19];
extern const char cardSettingsTitle[];

s32 saveHeaderBuilt = 0;
s32 saveHeaderWritten = 0;
s32 saveSettingsWritten = 0;
s32 saveDirectoryWritten = 0;
u8 *saveSettingsBuffer = 0;

extern s32 PsyqStrlen(const s8 *text);

/*
 * Build the directory entry for the slot's save file: state 0x51, no next
 * block, one block of data, the fixed file name, and the XOR checksum.
 *
 * The fixed directory fields XOR to 0x71. Each filename byte contributes
 * once to the final checksum.
 */
static inline void prepareDirectoryEntry(s32 slot) {
    s32 i;
    u8 *nameBase;
    CardDirectoryEntry *entry = &cardDirectoryEntries[slot];

    memset(entry, 0, sizeof(*entry));
    entry->allocationState = 0x51;
    entry->nextBlock[0] = 0xFF;
    entry->nextBlock[1] = 0xFF;
    entry->fileSize[1] = (entry->fileSize[1] & 0x1F) | 0x20;
    memcpy(cardDirectoryEntries[slot].filenameArea, cardSettingsFilename, sizeof(cardSettingsFilename));
    entry->checksum = 0x71;
    nameBase = cardDirectoryEntries[0].filenameArea;
    for (i = 0; i < PsyqStrlen((s8 *)(slot * sizeof(CardDirectoryEntry) + (u32)nameBase)); i++) {
        cardDirectoryEntries[slot].checksum ^= cardDirectoryEntries[slot].filenameArea[i];
    }
}

/*
 * One step of saving the settings to a memory card. Call it every frame until
 * it stops returning -1. The four steps are: build the file header in memory,
 * write the header and collect the settings, write the settings, then write
 * the directory entry. Returns 0x11 if a card call reports that error, 1 when
 * the last step completes and -1 while there is more to do.
 */
s32 stepCardSave(s32 slot) {
    s32 status;
    s32 i;
    /* Retail's frame has 8 bytes of local space that no instruction touches.
     * What the original declared there is unknown. */
    s32 unused[2];

    if (!saveHeaderBuilt) {
        CardFileHeader *header;
        resetCardTransferState(0);
        header = &cardFileHeaders[slot];
        memset(header, 0, sizeof(*header));
        header->magic = 0x4353;
        header->iconType = 0x13;
        header->blocks = 1;
        encodeCardTitleString((const u8 *)cardSettingsTitle, cardFileHeaders[slot].title);
        memcpy(cardFileHeaders[slot].icons, saveCardFrames, sizeof(saveCardFrames));
        memcpy(cardFileHeaders[slot].palette, saveCardPalette, sizeof(saveCardPalette));
        saveHeaderBuilt = 1;
        return CARD_TRANSFER_PENDING;
    }
    if (!saveHeaderWritten) {
        status = pollCardFileHeaderWrite((u8)slot, &cardFileHeaders[slot]);
        if (status == CARD_TRANSFER_ERROR)
            return status;
        if (status == CARD_TRANSFER_COMPLETE) {
            u8 *dst;
            saveHeaderWritten = status;
            cardFileHeaderReadMask &= ~(0x80000000u >> slot);
            /* Retail writes all 60 sectors after filling only the settings and four player records. */
            dst = allocateHeapBlock(CARD_SETTINGS_TRANSFER_BYTES);
            saveSettingsBuffer = dst;
            memcpy(dst, &menuBattleSettings.options, sizeof(BattleOptions));
            dst += sizeof(BattleOptions);
            for (i = 0; i < 4; i++) {
                memcpy(dst, &menuBattleSettings.participants[i].settings, sizeof(BattleParticipantSettings));
                dst += sizeof(BattleParticipantSettings);
            }
        }
    } else if (!saveSettingsWritten) {
        status = pollCardSettingsWrite((u8)slot, saveSettingsBuffer);
        if (status == CARD_TRANSFER_ERROR)
            return status;
        if (status == CARD_TRANSFER_COMPLETE) {
            freeHeapBlock(saveSettingsBuffer);
            saveSettingsBuffer = 0;
            saveSettingsWritten = status;
            prepareDirectoryEntry(slot);
        }
    } else if (!saveDirectoryWritten) {
        status = pollCardDirectoryWrite((u8)slot, &cardDirectoryEntries[slot]);
        if (status == CARD_TRANSFER_ERROR)
            return status;
        if (status == CARD_TRANSFER_COMPLETE) {
            saveDirectoryWritten = status;
            saveHeaderBuilt = 0;
            saveHeaderWritten = 0;
            saveSettingsWritten = 0;
            saveDirectoryWritten = 0;
            return CARD_TRANSFER_COMPLETE;
        }
    }
    return CARD_TRANSFER_PENDING;
}
