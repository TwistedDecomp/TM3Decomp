#include "entity_dispatch.h"
#include "owner_effect_transform.h"

void updateFlameEmitter(FlameEmitter *effect) {
    s32 c;
    s32 cc;

    if (updateJitteredEffectTransform(effect) == 0) {
        requestEntityRemoval(effect);
    }
    spawnEntity(ENTITY_ANIMATED_EFFECT, 0, effect->owner, &effect->position, &effect->projected, 0x50, 0x50, 0xF);
    c = effect->age;
    cc = c;
    c = c + 1;
    effect->age = c;
    if (effect->lifetime < cc) {
        requestEntityRemoval(effect);
    }
}
