#include "pad_alignment.h"

void sendAtMainMode(PadPort *p) {
    s32 b = p->requestState;
    switch (b) {
    case 2:
        p->command = 0x44;
        p->commandData = &p->mode;
        p->commandSize = b;
        break;
    case 3:
        p->command = 0x4D;
        p->commandData = p->aligned;
        p->commandSize = 6;
        break;
    }
}
