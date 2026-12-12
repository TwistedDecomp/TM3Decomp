#ifndef TM3_CD_LOCATION_H
#define TM3_CD_LOCATION_H

#include "common.h"

typedef struct {
    u8 minute, second, sector, track;
} CdlLOC;

CdlLOC *CdIntToPos(s32 sector, CdlLOC *position);

s32 CdPosToInt(CdlLOC *position);

#endif
