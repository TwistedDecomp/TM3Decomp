// @STATE: TRUE MATCH (cont.190f) — REAL PsyQ 4.4 cc1psx + '-O2 -G 8'; converted by the maspsx lw-via-v0 dialect gating (bare arg-load macros now expand dest-as-carrier on real-compiler input, matching real ASPSX).
#include "pad_alignment.h"

extern s32 D_80087C54;
extern s32 _padModeMtap;
extern s32 D_80087C4C;

s32 readPadResponseLength(PadPort *port) {
    s32 v;
    s32 a1;

    if (D_80087C54 != 0) {
        D_80087BEC(port->subports + 2);
        D_80087BEC(port->subports + 3);
    }

    a1 = 0;
    if (port->command == 0) {
        a1 = _padModeMtap;
    }

    v = _padSioRW2(port, a1);
    if (v < 0) {
        return v;
    }

    v = (v & 0xF) << 1;
    D_80087C4C = v;
    if (v != 0) {
        return 0;
    }
    D_80087C4C = 0x20;
    return 0;
}
