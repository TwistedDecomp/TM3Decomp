#ifndef TM3_CARD_SETTINGS_H
#define TM3_CARD_SETTINGS_H

#include "battle_state.h"
#include "card_transfer.h"

/* Each card file reserves 60 sectors after its header. */
enum { CARD_SETTINGS_TRANSFER_BYTES = CARD_SETTINGS_SECTORS * CARD_SECTOR_BYTES };

typedef u8 CardParticipantRecord[sizeof(BattleParticipantSettings)];

typedef struct {
    BattleOptions options;
    CardParticipantRecord participants[4];
} CardSettings;

#endif
