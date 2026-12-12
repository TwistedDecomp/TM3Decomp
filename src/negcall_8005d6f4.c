#include "cd_sector.h"

s32 CdGetSector(void *destination, s32 words) {
    return !CD_getsector(destination, words);
}
