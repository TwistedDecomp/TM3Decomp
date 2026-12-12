#include "disc_file.h"
#include "cd_control.h"
#include "cd_read.h"

void setDiscDoubleSpeed(void) {
    u8 buf[8];
    buf[0] = CdlModeSpeed;
    while (CdControl(CdlSetmode, buf, 0) == 0) {
        recoverDiscRead();
    }
}
