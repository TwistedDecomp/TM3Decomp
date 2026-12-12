#include "card_state.h"
#include "common.h"

extern s32 PsyqStrncmp(const s8 *, const s8 *, s32);
extern const char cardSettingsFilename[];

s32 findSettingsSaveSlot(void) {
    s32 firstEmpty = -1;
    s32 slot;
    for (slot = 0; slot < CARD_SLOT_COUNT; slot++) {
        const s8 *name = cardSlotFilename(slot);
        if (name == 0) {
            if (firstEmpty == -1) {
                firstEmpty = slot;
            }
        } else if (name != (const s8 *)-1 && PsyqStrncmp((const s8 *)cardSettingsFilename, name, 18) == 0) {
            return slot;
        }
    }
    return firstEmpty;
}
