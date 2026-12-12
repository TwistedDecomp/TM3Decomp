#include "pad_alignment.h"

void _padInitMtapSeq(void) {
    D_80087BEC = mtapSendAuto;
    _padFuncChkEng = mtapChkEngCmd;
    D_80087BF4 = mtapRecvAuto;
}
