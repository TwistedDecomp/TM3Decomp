#include "ribbon_effect.h"

void updateTexturedRibbon(RibbonEffect *effect) {
    updateRibbonPath(effect);
    effect->age++;
}
