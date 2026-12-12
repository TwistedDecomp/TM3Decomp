#include "entity_storage.h"
#include "entity_spawn.h"
#include "tracked_sound.h"

void updateTrackedEffectPosition(TrackedSound *effect) {
    EffectPosition *current, *tracked;
    u8 *object;

    if (effect->lifetime > 0 && ++effect->age > effect->lifetime) {
        requestEntityRemoval(effect);
    } else if (effect->flags & SOUND_FOLLOW_OWNER) {
        current = &effect->current;
        setEffectPosition(&effect->previous, effect->current.x, current->y, current->z);
        object = effect->tracked;
        tracked = (EffectPosition *)entityHeaderFromPayload(object)->position;
        setEffectPosition(current, tracked->x, tracked->y, tracked->z);
    }
}
