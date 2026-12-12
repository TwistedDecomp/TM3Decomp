#include "map_transition.h"
#include "identity_rotation.h"

s32 initializeMapTransition(MapTransition *transition, MapEntry **arguments) {
    MapEntry *entry = *arguments;
    MapFrame *frame;
    Matrix *source;
    EffectPosition *origin;

    transition->entry = entry;
    transition->state = entry->state;
    frame = &entry->frames[entry->state];
    source = &frame->target;
    origin = (EffectPosition *)&frame->origin;
    SET_IDENTITY_ROTATION(&transition->current);
    transition->current.transform.t[0] = origin->x;
    transition->current.transform.t[1] = origin->y;
    transition->current.transform.t[2] = origin->z;
    transition->target.m[0] = source->m[0];
    transition->target.m[3] = source->m[3];
    transition->target.m[6] = source->m[6];
    transition->target.m[1] = source->m[1];
    transition->target.m[4] = source->m[4];
    transition->target.m[7] = source->m[7];
    transition->target.m[2] = source->m[2];
    transition->target.m[5] = source->m[5];
    transition->target.m[8] = source->m[8];
    transition->target.t[0] = source->t[0];
    transition->target.t[1] = source->t[1];
    transition->target.t[2] = source->t[2];
    setEffectPosition((EffectPosition *)entityHeaderFromPayload(transition)->position,
                      transition->current.transform.t[0],
                      transition->current.transform.t[1],
                      transition->current.transform.t[2]);
    if (entry->frames[entry->state].emissionRate >= 29) {
        transition->emissionInterval = 2;
    } else {
        transition->emissionInterval = 30 - entry->frames[entry->state].emissionRate;
    }
    transition->primitive = 0;
    transition->age = 0;
    transition->motion.fields.angle = 0;
    transition->motion.fields.rotating = entry->frames[entry->state].deferred & 1;
    transition->motion.fields.translating = entry->frames[entry->state].deferred & 2;
    transition->angularSpeed = 0;
    transition->speed = 0;
    return 1;
}
