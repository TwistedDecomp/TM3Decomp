#include "actor_path.h"

#include "navigation_angle.h"

static inline s32 pathTurnArcSine(s32 dot, const s16 *angles) {
    dot = clampNavigationCosine(dot);
    return dot < 0 ? -angles[-dot] : angles[dot];
}

static inline s16 endpointSpeed(const ActorUpdate *actor, u8 nodeKind) {
    if (!nodeKind)
        return 1000;
    return actor->driveSettings->pathSpeed;
}

static inline s32 segmentLengthXZ(s32 x, s32 z) {
    return SquareRoot0((u32)(x * x) + (u32)(z * z));
}

static inline const NavigationNode *pathNode(const ActorUpdate *actor, s32 index,
                                             const NavigationMap *map) {
    return navigationNodeAt((u16)actor->path[index], map);
}

void calculateActorPathSpeed(ActorUpdate *actor) {
    NavigationPoint segment, previous;
    s32 i, distance, length;

    actor->speedAdjustmentActive = 0;
    if (actor->pathIndex + 1 < actor->pathLength) {
        actor->pathSpeed = actor->driveSettings->pathSpeed;
        actor->pathSpeedScale = 4096;
        previous.x =
            navigationMap.nodes[(u16)actor->path[actor->pathIndex]].x - actor->mapPosition.point.x;
        previous.z =
            navigationMap.nodes[(u16)actor->path[actor->pathIndex]].z - actor->mapPosition.point.z;
        length = segmentLengthXZ(previous.x, previous.z);
        if (length) {
            previous.x = previous.x * 4096 / length;
            previous.z = previous.z * 4096 / length;
        } else {
            previous.x = 0;
            previous.z = 0;
        }
        distance = 0;
        for (i = actor->pathIndex + 1; i < actor->pathLength; ++i) {
            const NavigationMap *map = &navigationMap;
            const s16 *angles = navigationAsinAngles;
            s32 dot, angle, scale, segmentLength;

            const NavigationNode *from = pathNode(actor, i - 1, map);
            if ((from->kind == 1 && pathNode(actor, i, map)->kind == 1) ||
                distance > actor->lookAheadDistance) {
                return;
            }
            segment.x = pathNode(actor, i, map)->x - pathNode(actor, i - 1, map)->x;
            segment.z = pathNode(actor, i, map)->z - pathNode(actor, i - 1, map)->z;
            segmentLength = segmentLengthXZ(segment.x, segment.z);
            if (segmentLength) {
                segment.x = segment.x * 4096 / segmentLength;
                segment.z = segment.z * 4096 / segmentLength;
            } else {
                segment.x = 0;
                segment.z = 0;
            }
            distance += (u32)segmentLength;
            dot = (s32)((u32)(previous.x * segment.x) + (u32)(previous.z * segment.z)) / 4096;
            angle = pathTurnArcSine(dot, angles);
            /* Straight ahead gives full speed. A reversal gives the minimum. */
            scale = angle + 2048;
            scale = scale * scale / 4096;
            if (scale < actor->pathSpeedScale) {
                actor->pathSpeedScale = scale;
                actor->pathSpeed = actor->driveSettings->pathSpeed * actor->pathSpeedScale / 4096;
                if (actor->pathSpeed < 1000) {
                    actor->pathSpeed = 1000;
                }
            }
            previous = segment;
        }
    } else {
        const NavigationNode *node;
        actor->pathSpeedScale = 4096;
        node = pathNode(actor, actor->pathIndex, &navigationMap);
        actor->pathSpeed = endpointSpeed(actor, node->kind);
    }
}
