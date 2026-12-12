#include "gte_vector.h"
#include "player_view.h"

static inline void setAxis(TransformAxis *axis, s32 x, s32 y, s32 z) {
    axis->x = x;
    axis->y = y;
    axis->z = z;
}

void setPlayerViewDirection(PlayerView *view, TransformVector *origin, TransformVector *direction) {
    TransformVector *position;
    s32 x = origin->x;
    s32 y = origin->y;
    s32 z = origin->z;

    view->position.x = x;
    position = &view->position;
    position->y = y;
    position->z = z;
    gteNormalizeVec32To16(&direction->x, &view->forward.x);
    setAxis(&view->right, view->forward.z, 0, -view->forward.x);
    gteNormalizeVec16To16(&view->right.x, &view->right.x);
    gteCrossVec16Q12(&view->forward.x, &view->right.x, &view->up.x);
    gteNormalizeVec16To16(&view->up.x, &view->up.x);
}
