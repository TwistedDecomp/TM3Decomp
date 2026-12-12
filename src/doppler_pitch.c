#include "gte_vector.h"
#include "entity_voice.h"

s32 calculateDopplerPitch(PlayerView *listener, TrackedSound *state) {
    TransformAxis axis, velocity;
    TransformVector direction;
    s32 sourceSpeed, listenerSpeed, ratio;

    POSITION_DELTA(&direction, &state->current, &listener->position);
    gteNormalizeVec32To16(&direction.x, &axis.x);

    POSITION_DELTA(&velocity, &state->current, &state->previous);
    sourceSpeed = gteDotVec16Q12(&velocity.x, &axis.x);

    POSITION_DELTA(&velocity, &listener->position, &listener->previous);
    listenerSpeed = gteDotVec16Q12(&velocity.x, &axis.x);

    ratio = (s32)(((u32)listenerSpeed + 0x222) << 12) / (s32)((u32)sourceSpeed + 0x222);
    if ((u32)ratio > 0x2000)
        return state->pitch;
    return (state->pitch * ratio + 0x800) >> 12;
}
