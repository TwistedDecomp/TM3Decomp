#include "cd_location.h"

static inline s32 toBcd(s32 value) {
    return (value / 10) * 16 + value % 10;
}

CdlLOC *CdIntToPos(s32 sector, CdlLOC *position) {
    s32 seconds;
    s32 minutes;
    sector += 150;
    seconds = sector / 75;
    sector %= 75;
    minutes = seconds / 60;
    seconds %= 60;
    position->sector = toBcd(sector);
    position->second = toBcd(seconds);
    position->minute = toBcd(minutes);
    return position;
}
