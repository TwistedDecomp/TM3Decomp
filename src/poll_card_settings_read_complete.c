#include "card_transfer.h"

s32 pollCardSettingsReadComplete(u32 slot, void *buffer) {
    return pollCardSettingsRead(slot & 0xFF, buffer) == CARD_TRANSFER_COMPLETE;
}
