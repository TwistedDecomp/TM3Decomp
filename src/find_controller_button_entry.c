#include "controller_lookup.h"

ControllerEntry *findControllerButtonEntry(s32 mask, s32 profile) {
    s32 i;
    s32 glyph;
    s32 count;
    ControllerEntry *entry;

    s32 skipA, skipF, specialMode;
    count = CONTROLLER_BUTTON_ENTRY_COUNT;
    i = 0;
    specialMode = 1;
    skipA = 'a';
    skipF = 'f';
    for (entry = controllerButtonEntries; i < count; i++, entry++) {
        if (!(entry->mask & mask)) {
            continue;
        }
        if (profile == specialMode) {
            goto special;
        }
        glyph = entry->glyphCode;
        if (glyph == skipA) {
            continue;
        }
        if (glyph == skipF) {
            continue;
        }
        break;
    special:
        glyph = entry->glyphCode - 'h';
        if ((u32)glyph < 2) {
            continue;
        }
        break;
    }

    if (i < count) {
        return &controllerButtonEntries[i];
    } else {
        return 0;
    }
}
