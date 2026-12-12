#include "spu_voice.h"

void setCdMixVolume(s32 volume) {
    s16 v = (s16)((volume * 0x3FFF) / 16);
    SpuSetCommonCDVolume(v, v);
}
