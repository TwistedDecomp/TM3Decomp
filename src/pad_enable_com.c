#include "pad_alignment.h"

extern s32 _padChanStop;
extern s32 D_80087C24;
extern s32 _padIntExec;
extern PadPort *_padInfoDir;
extern void (*_padFuncClrInfo)(PadPort *port);
extern s32 D_800D82B0[];

typedef enum {
    PAD_PORT_ONE = 1,
    PAD_PORT_TWO = 2
} PadPortMask;

u32 PadEnableCom(u32 requested) {
    PadPortMask ports = (PadPortMask)requested;
    /* The service tracks the first and last active ports as zero-based indices. */
    u32 previous = ((u32)_padChanStop << 1) | (D_80087C24 == 0);

    if (previous == requested) {
        return previous;
    }

    _padIntExec = 0;

    if (ports & PAD_PORT_ONE) {
        s32 idleFrames = D_800D82B0[0];
        D_80087C24 = 0;
        if (idleFrames >= 150) {
            _padFuncClrInfo(&_padInfoDir[0]);
        }
        D_800D82B0[0] = 0;
    } else {
        D_80087C24 = 1;
    }

    if (ports & PAD_PORT_TWO) {
        s32 idleFrames = D_800D82B0[1];
        _padChanStop = 1;
        if (idleFrames >= 150) {
            _padFuncClrInfo(&_padInfoDir[1]);
        }
        D_800D82B0[1] = 0;
    } else {
        _padChanStop = 0;
    }

    _padIntExec = 1;

    return previous;
}
