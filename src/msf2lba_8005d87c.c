#include "cd_location.h"

s32 CdPosToInt(CdlLOC *position) {
    s32 seconds = ((position->minute >> 4) * 10 + (position->minute & 0xF)) * 60 + ((position->second >> 4) * 10 + (position->second & 0xF));
    return seconds * 75 + ((position->sector >> 4) * 10 + (position->sector & 0xF)) - 150;
}
