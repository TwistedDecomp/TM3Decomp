#ifndef TM3_CAMPAIGN_LEVEL_H
#define TM3_CAMPAIGN_LEVEL_H

#include "game_random.h"
#include "common.h"

typedef struct {
    u8 opponentLimit[3];
    s8 finalOpponent;
    s32 track;
} CampaignLevel;

extern CampaignLevel campaignLevels[8];
extern const char *campaignLevelNames[8];

static inline s32 chooseRegularDriver(void) {
    CampaignLevel *levels = campaignLevels;
    CampaignLevel *entry;
    s32 random, candidate;
    u32 level;

    do {
        random = nextGameRandom();
        candidate = random % 16;
        level = 0;
        entry = levels;
        for (; level < 8; ++level) {
            if (candidate == entry->finalOpponent)
                break;
            ++entry;
        }
    } while (level < 8);
    return candidate;
}

#endif
