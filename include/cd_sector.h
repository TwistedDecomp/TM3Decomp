#ifndef TM3_CD_SECTOR_H
#define TM3_CD_SECTOR_H

#include "common.h"

s32 CdGetSector(void *destination, s32 words);
s32 CdGetSector2(void *destination, s32 words);
s32 CD_getsector(void *destination, s32 words);
s32 CD_getsector2(void *destination, s32 words);

#endif
