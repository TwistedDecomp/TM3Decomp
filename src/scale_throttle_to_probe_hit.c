#include "actor_steering.h"
#include "gte_sqrt.h"

/* Scale forward throttle by the distance from the car to its probe hit. */
void scaleThrottleToProbeHit(ActorUpdate *actor) {
    s16 delta[2];
    s32 distance, ratio, scale, scaled;

    delta[0] = actor->probeIntersection[0] - actor->mapPosition.point.x;
    delta[1] = actor->probeIntersection[1] - actor->mapPosition.point.z;
    distance = SquareRoot0((u32)(delta[0] * delta[0]) + delta[1] * delta[1]);
    ratio = (s32)((u32)distance << 12) / actor->predictedTravel;
    if (ratio >= 0) {
        if (ratio <= 4096)
            scale = ratio;
        else
            scale = 4096;
    } else {
        scale = 0;
    }

    scaled = actor->driveSettings->throttle * scale;
    if (scaled < 0)
        scaled += 4095;
    actor->requestedInput[THROTTLE_INPUT] = scaled >> 12;
    actor->requestedInput[BRAKE_INPUT] = 0;
}
