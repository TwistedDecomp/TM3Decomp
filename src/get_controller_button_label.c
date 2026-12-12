#include "controller_lookup.h"

const char *getControllerButtonLabel(u16 mask, s32 profile) {
    ControllerEntry *entry = findControllerButtonEntry(mask, profile);
    if (entry == 0) {
        return 0;
    }
    return entry->label;
}
