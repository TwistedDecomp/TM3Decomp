#include "battle_state.h"
#include "spu_voice.h"
#include "cd_playlist.h"


void restoreMusicMixVolume(s32 index) {
    setCdMixVolume(gBattleState.options.cdVolume);
}
