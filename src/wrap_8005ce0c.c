#include "cd_location.h"

extern s32 CdGetToc2(s32 mode, void *buffer);

s32 CdGetToc(CdlLOC *positions) {
    return CdGetToc2(1, positions);
}
