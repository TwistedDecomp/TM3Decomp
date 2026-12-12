#ifndef TM3_CONTROLLER_LOOKUP_H
#define TM3_CONTROLLER_LOOKUP_H

#include "common.h"

typedef struct {
    u16 mask;
    u8 pad02[2];
    const char *label;
    u8 glyphCode;
    u8 pad09[3];
} ControllerEntry;

enum { CONTROLLER_BUTTON_ENTRY_COUNT = 18 };
extern ControllerEntry controllerButtonEntries[CONTROLLER_BUTTON_ENTRY_COUNT];

ControllerEntry *findControllerButtonEntry(s32 mask, s32 profile);
const char *getControllerButtonLabel(u16 mask, s32 profile);
s32 getControllerButtonGlyph(u16 mask, s32 profile);

#endif
