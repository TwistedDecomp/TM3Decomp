#include "controller_lookup.h"

s32 getControllerButtonGlyph(u16 mask, s32 profile) {
    ControllerEntry *entry = findControllerButtonEntry(mask, profile);
    if (entry == 0) {
        return -1;
    }
    return (s8)entry->glyphCode;
}
