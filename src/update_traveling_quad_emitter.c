#include "entity_spawn.h"
#include "owner_effect_transform.h"

void updateTravelingQuadEmitter(struct OwnerEffect *effect) {
    s32 nextFrame;
    const QuadTexture *texture;

    if (!updateOwnerEffectTransform(effect) || effect->age >= effect->lifetime) {
        requestEntityRemoval(effect);
        return;
    }

    ++effect->age;
    nextFrame = effect->frame + 1;
    effect->frame = nextFrame;
    if (nextFrame >= effect->textures->count)
        effect->frame = 0;
    texture = effect->textures->frames[effect->frame].texture;
    spawnEntity(ENTITY_TRAVELING_QUAD, effect->owner, texture, &effect->matrix.transform,
                  &effect->position, &effect->projected, 100, 40, 15);
}
