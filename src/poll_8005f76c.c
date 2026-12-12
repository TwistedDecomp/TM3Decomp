#include "vblank.h"
#include "cd_read_state.h"

/* D_80086840 labels the startFrame member of cdReadState in the linker map. */
extern s32 D_80086840;
#define READ_FROM_FRAME(frame) ((CdReadState *)((u32)(frame) - (u32)&((CdReadState *)0)->startFrame))

s32 CdReadSync(s32 mode, u8 *result) {
    s32 *startFrame = &D_80086840;
    s32 status;

    do {
        if (VSync(-1) > (s32)((u32)*startFrame + 0x4B0)) {
            status = -1;
            goto done;
        }
        if (READ_FROM_FRAME(startFrame)->sectorsRemaining < 0) {
            goto reset;
        }
        if (!(VSync(-1) > (s32)((u32)READ_FROM_FRAME(startFrame)->lastProgressFrame + 0x3C))) {
            goto readStatus;
        }
    reset:
        cd_read_retry(1);
        status = READ_FROM_FRAME(startFrame)->requestedSectors;
        goto done;
    readStatus:
        status = READ_FROM_FRAME(startFrame)->sectorsRemaining;
    done:
        ;
    } while (mode == 0 && status > 0);

    CdReady(1, result);
    return status;
}
