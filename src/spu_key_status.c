#include "spu_voice.h"


extern volatile u16 *_spu_RXX;
extern u32 _spu_keystat;

s32 SpuRGetAllKeysStatus(s32 first, s32 last, char *status) {
    s32 voice;

    if (first < 0)
        first = 0;
    if (first >= 24)
        return -3;
    if (last >= 24)
        last = 23;
    if (last < 0)
        return -3;
    if (last < first)
        return -3;

    for (voice = first; voice < last + 1; voice++) {
        s32 voiceOffset = voice * 8;
        u16 envelope = _spu_RXX[voiceOffset + 6];
        if (_spu_keystat & (1u << voice)) {
            if (envelope)
                status[voice] = SPU_ON;
            else
                status[voice] = SPU_ON_ENV_OFF;
        } else {
            if (envelope)
                status[voice] = SPU_OFF_ENV_ON;
            else
                status[voice] = SPU_OFF;
        }
    }
    return 0;
}
