#include "tracked_sound.h"
#include "menu_battle_settings.h"
#include "entity_dispatch.h"
#include "input_slot.h"

extern void applyMenuSampleVolume(s32 a);

void updateSoundVolumeChoice(void) {
    if (controllerInputSlots[0].inputFlags & 0x2000) {
        BattleState *settings = &menuBattleSettings;
        s32 v = settings->options.soundVolume;
        if (v < 0x10) {
            settings->options.soundVolume = v + 1;
        }
    }
    if (controllerInputSlots[0].inputFlags & 0x8000) {
        BattleState *settings = &menuBattleSettings;
        s32 v = settings->options.soundVolume;
        if (v > 0) {
            settings->options.soundVolume = v - 1;
        }
    }
    applyMenuSampleVolume(menuBattleSettings.options.soundVolume);
    if (findTrackedSound(0, 2) == 0) {
        spawnEntity(ENTITY_TRACKED_SOUND, 2, 0);
    }
}
