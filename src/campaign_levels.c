#include "campaign_level.h"

/* Limits for each difficulty, final opponent (-1 for none), and final-opponent track offset. */
CampaignLevel campaignLevels[8] = {
    { { 2, 2, 2 }, -1, 0 }, /* HOLLYWOOD */
    { { 3, 3, 3 }, 14, 3 }, /* WASHINGTON */
    { { 3, 3, 3 }, -1, 0 }, /* HANGAR 18 */
    { { 5, 5, 5 }, -1, 0 }, /* NORTH POLE */
    { { 6, 6, 6 },  7, 2 }, /* LONDON */
    { { 6, 6, 6 }, -1, 0 }, /* TOKYO */
    { { 6, 6, 6 }, -1, 0 }, /* EGYPT */
    { { 5, 5, 5 }, 15, 1 }, /* BLIMP */
};
