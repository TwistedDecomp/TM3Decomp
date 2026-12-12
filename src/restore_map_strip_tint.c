#include "map_settings.h"
#include "entity_spawn.h"

extern s32 overlayTintIndex;
extern u8 overlayTintRed;
extern u8 overlayTintGreen;
extern u8 overlayTintBlue;

void restoreMapStripTint(struct Entity *entity) {
    MapSettings *settings = activeMapSettings;
    overlayTintRed = settings->color15[0];
    overlayTintGreen = settings->color15[1];
    overlayTintBlue = settings->color15[2];
    overlayTintIndex = 0;
}
