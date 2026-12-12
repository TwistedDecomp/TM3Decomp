#include "card_transfer.h"

s32 cardFormatStarted = 0;
s32 cardFormatHeaderWritten = 0;
s32 cardFormatBackupWritten = 0;

s32 stepCardFormat(void) {
    s32 status;

    if (cardFormatStarted == 0) {
        resetCardTransferState(0);
        cardFormatStarted = 1;
        return CARD_TRANSFER_PENDING;
    }

    if (cardFormatHeaderWritten == 0) {
        status = pollFormatCardHeader();
        if (status == CARD_TRANSFER_ERROR) {
            return CARD_TRANSFER_ERROR;
        }
        if (status == CARD_TRANSFER_COMPLETE) {
            cardFormatHeaderWritten = status;
        }
        return CARD_TRANSFER_PENDING;
    }

    if (cardFormatBackupWritten != 0) {
        return CARD_TRANSFER_PENDING;
    }

    status = pollFormatCardBackupHeader();
    if (status == CARD_TRANSFER_ERROR) {
        return CARD_TRANSFER_ERROR;
    }
    if (status != CARD_TRANSFER_COMPLETE) {
        return CARD_TRANSFER_PENDING;
    }
    cardFormatBackupWritten = status;
    cardFormatStarted = 0;
    cardFormatHeaderWritten = 0;
    cardFormatBackupWritten = 0;
    return CARD_TRANSFER_COMPLETE;
}
