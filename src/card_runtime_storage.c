/* Startup clears these NOLOAD objects in RAM. */
#include "card_packet_storage.h"
#include "card_title.h"

#define STORAGE(name) __attribute__((section(".runtime." #name)))

u8 cardGlyphUploadBuffer[] STORAGE(cardGlyphUploadBuffer) = { 0 };
CardSlotPacket cardSlotPackets[2] STORAGE(cardSlotPackets) = { 0 };
CardIconTile cardSlotBackdropTiles[2] STORAGE(cardSlotBackdropTiles) = { 0 };
CardGridPacket cardGridPackets[2][CARD_SLOT_COUNT] STORAGE(cardGridPackets) = { 0 };
CardIconTile cardGridBackdropTiles[2][CARD_SLOT_COUNT] STORAGE(cardGridBackdropTiles) = { 0 };
CardIconTile cardGridSelectionTiles[2] STORAGE(cardGridSelectionTiles) = { 0 };
u8 erasedCardSector[CARD_SECTOR_BYTES] STORAGE(erasedCardSector) = { 0 };
CardHeaderSector cardHeaderSector STORAGE(cardHeaderSector) = { 0 };
CardDirectoryEntry cardDirectoryEntries[CARD_SLOT_COUNT] STORAGE(cardDirectoryEntries) = { 0 };
CardFileHeader cardFileHeaders[CARD_SLOT_COUNT] STORAGE(cardFileHeaders) = { 0 };
