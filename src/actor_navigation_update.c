#include "actor_update.h"
#include "gte_sqrt.h"
#include "navigation_map.h"

void updateActorNavigation(ActorUpdate *actor) {
    NavigationRegion *region;
    s32 dz, length;

    actor->predictedPosition[0] = actor->worldPosition[0] +
        (u32)actor->driveSettings->predictionScale *
        ((u32)actor->worldPosition[0] - actor->mapPosition.point.x);
    dz = (u32)actor->driveSettings->predictionScale *
        ((u32)actor->worldPosition[2] - actor->mapPosition.point.z);
    actor->mapPosition.point.x = actor->worldPosition[0];
    actor->mapPosition.point.z = actor->worldPosition[2];
    actor->predictedPosition[1] = (u32)actor->worldPosition[2] + dz;
    actor->movementDirection[0] = actor->predictedPosition[0] - actor->mapPosition.point.x;
    actor->movementDirection[1] = actor->predictedPosition[1] - actor->mapPosition.point.z;
    length = SquareRoot0((u32)(actor->movementDirection[0] * actor->movementDirection[0]) +
                         (u32)(actor->movementDirection[1] * actor->movementDirection[1]));
    if (length) {
        actor->movementDirection[0] = actor->movementDirection[0] * 4096 / length;
        actor->movementDirection[1] = actor->movementDirection[1] * 4096 / length;
    } else {
        actor->movementDirection[0] = 0;
        actor->movementDirection[1] = 0;
    }

    actor->predictedTravel = length;
    actor->targetDelta[0] = 0;
    actor->targetDelta[1] = 0;
    actor->previousNode = actor->node;
    region = findNavigationRegion(actor->worldPosition[1]);
    if (region == actor->region) {
        actor->region = region;
        actor->cell = findNavigationCell(region, actor->cell, actor->mapPosition.point,
                                         (NavigationCell *)999);
        actor->node = selectActorNavigationNode(actor, actor->previousNode);
    } else {
        actor->region = region;
        actor->cell = findNavigationCell(region, region->cells, actor->mapPosition.point,
                                         (NavigationCell *)999);
        actor->node = selectActorNavigationNode(actor, -1);
    }
    actor->healthFraction = actorHealthFraction(actor);
}
