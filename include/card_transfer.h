#ifndef TM3_CARD_TRANSFER_H
#define TM3_CARD_TRANSFER_H

#include "common.h"

typedef struct {
    u16 signature;
    u8 reserved02[125];
    u8 checksum;
} CardHeaderSector;

extern CardHeaderSector cardHeaderSector;

enum { CARD_TRANSFER_PENDING = -1, CARD_TRANSFER_COMPLETE = 1, CARD_TRANSFER_ERROR = 0x11 };
enum { CARD_UNFORMATTED, CARD_FORMATTED, CARD_FORMAT_UNKNOWN };
enum { CARD_READ, CARD_WRITE };
enum { CARD_REUSE_BUFFER, CARD_ADVANCE_BUFFER };

void resetCardTransferState(u8 port);
s32 getCardFormatState(void);
s32 pollCardSectorTransfer(s32 direction, u16 sector, u16 count, void *buffer, s32 advanceBuffer);
s32 pollCardHeaderRead(CardHeaderSector *buffer);
void writeCardHeaderSector(CardHeaderSector *buffer);
struct CardFileHeader;

enum {
    CARD_SECTOR_BYTES = 128,
    CARD_MC_SIGNATURE = 0x434D,
    CARD_SLOT_COUNT = 15,
    CARD_FILE_SECTORS = 64,
    CARD_BACKUP_HEADER_SECTOR = CARD_FILE_SECTORS - 1,
    CARD_TOTAL_SECTORS = 1024,
    CARD_HEADER_SECTORS = 4,
    CARD_SETTINGS_SECTORS = CARD_FILE_SECTORS - CARD_HEADER_SECTORS
};

extern u8 erasedCardSector[CARD_SECTOR_BYTES];

enum { CARD_FILENAME_OFFSET = 0x0A };

typedef struct {
    u8 allocationState;
    u8 reserved01[3];
    u8 fileSize[4];
    u8 nextBlock[2];
    u8 filenameArea[0x7F - CARD_FILENAME_OFFSET];
    u8 checksum;
} CardDirectoryEntry;

#define cardDirectoryEntries D_800D42B8
extern CardDirectoryEntry cardDirectoryEntries[CARD_SLOT_COUNT];

s32 pollCardDirectoryRead(s32 slot, CardDirectoryEntry *buffer);
s32 pollCardDirectoryWrite(s32 slot, CardDirectoryEntry *buffer);
s32 pollCardFileHeaderRead(s32 slot, struct CardFileHeader *buffer);
s32 pollCardFileHeaderWrite(s32 slot, struct CardFileHeader *buffer);
s32 pollCardSettingsRead(s32 slot, u8 *buffer);
s32 pollCardSettingsReadComplete(u32 slot, void *buffer);
s32 pollCardSettingsWrite(s32 slot, u8 *buffer);

void writeAllocatedCardDirectoryEntry(s32 slot);
void writeFreeCardDirectoryEntry(s32 slot);
s32 pollFormatCardHeader(void);
s32 pollFormatCardBackupHeader(void);
void writeInvalidCardSignature(void);
void fillCardWithErasedSectors(void);
s32 stepCardFormat(void);

#endif
