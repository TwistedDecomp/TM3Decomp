#include "spu_transfer.h"
#include "spu_voice.h"

void SpuSetVoiceVolume(s32 voice, s16 left, s16 right) {
    s32 leftVolume = left & 0x7FFF;
    s32 rightVolume = right & 0x7FFF;

    _spu_RXX[voice * 8] = leftVolume;
    _spu_RXX[voice * 8 + 1] = rightVolume;
    waitForSpuWrite(2, 1);
}
