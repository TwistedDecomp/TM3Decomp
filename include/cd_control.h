#ifndef TM3_CD_CONTROL_H
#define TM3_CD_CONTROL_H

#include "common.h"

/* Command interface from PsyQ LIBCD.H. */
enum {
    CdlNop = 0x01,
    CdlSetloc = 0x02,
    CdlPlay = 0x03,
    CdlReadN = 0x06,
    CdlStop = 0x08,
    CdlPause = 0x09,
    CdlMute = 0x0B,
    CdlDemute = 0x0C,
    CdlSetmode = 0x0E,
    CdlGetTN = 0x13,
    CdlGetTD = 0x14
};

#define CdlStatShellOpen 0x10
#define CdlComplete 2

s32 CdControl(u8 command, u8 *parameter, u8 *result);
s32 CdControlF(u8 command, u8 *parameter);
s32 CdControlB(u8 command, u8 *parameter, u8 *result);

#endif
