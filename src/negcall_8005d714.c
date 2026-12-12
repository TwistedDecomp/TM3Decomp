#include "cd_sector.h"

s32 CdGetSector2(void *destination, s32 words) {
    return !CD_getsector2(destination, words);
}
