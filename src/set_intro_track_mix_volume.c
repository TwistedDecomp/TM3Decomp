#include "battle_state.h"
#include "spu_voice.h"
#include "cd_playlist.h"


void setIntroTrackMixVolume(s32 index) {
    if (!index) {
        setCdMixVolume(0x10);
    } else {
        setCdMixVolume(gBattleState.options.cdVolume);
    }
}
