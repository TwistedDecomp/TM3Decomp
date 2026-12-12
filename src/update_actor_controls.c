#include "game_random.h"
#include "actor_update.h"
#include "navigation_map.h"


void updateActorControls(ActorUpdate *actor) {
    s32 frame = getBattleFrameNumber();
    s32 navigationLoaded = actorNavigationLoaded;
    s32 phase = frame & 3;
    void (*updateControl)(ActorUpdate *);

    actor->activePhase = phase;
    if (navigationLoaded && phase == actor->phase)
        updateActorNavigation(actor);

    updateControl = actor->updateControl;
    if (updateControl)
        updateControl(actor);
}
