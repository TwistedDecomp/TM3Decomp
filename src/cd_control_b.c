#include "cd_control.h"
#include "disc_callback.h"
extern s32 D_80086470[32];
extern DiscCallback D_800864F8;
extern u8 D_80086508;
extern s32 CD_cw(u8 command, u8 *param, u8 *result, s32 fast);
extern s32 CD_sync(s32 mode, u8 *result);

static inline s32 retryCommand(u8 command, u8 *param, u8 *result) {
    s32 retries;
    s32 commandByte;
    DiscCallback savedCallback;
    s32 *commandFlag;
    s32 exhausted;
    s32 nop;
    s32 *flagTable;

    commandByte = command & 0xFF;
    flagTable = D_80086470;
    savedCallback = D_800864F8;
    retries = 3;
    nop = CdlNop;
    commandFlag = &flagTable[commandByte];
    exhausted = -1;

    do {
        D_800864F8 = 0;
        if (commandByte != nop && (D_80086508 & CdlStatShellOpen) != 0) {
            CD_cw(CdlNop, 0, 0, 0);
        }
        if (param && commandFlag[0] && CD_cw(CdlSetloc, param, result, 0))
            continue;
        D_800864F8 = savedCallback;
        if (CD_cw(command & 0xFF, param, result, 0) == 0)
            return 0;
    } while (--retries != exhausted);

    D_800864F8 = savedCallback;
    return -1;
}

s32 CdControlB(u8 command, u8 *parameter, u8 *result) {
    if (retryCommand(command, parameter, result) != 0)
        return 0;
    return CD_sync(0, result) == CdlComplete;
}
