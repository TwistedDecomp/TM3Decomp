#include "spu_transfer.h"
#include "spu_voice.h"

void SpuSetVoicePitch(s32 voice, u16 pitch) {
    _spu_RXX[voice * 8 + 2] = pitch;
    waitForSpuWrite(2, 1);
}
