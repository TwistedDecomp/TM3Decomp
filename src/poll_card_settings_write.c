#include "card_transfer.h"

s32 pollCardSettingsWrite(s32 slot, u8 *buffer) {
    return pollCardSectorTransfer(CARD_WRITE, (slot & 0xFF) * CARD_FILE_SECTORS + CARD_FILE_SECTORS + CARD_HEADER_SECTORS, CARD_SETTINGS_SECTORS, buffer, CARD_ADVANCE_BUFFER);
}
