#include "player_view.h"

void aimPlayerViewAt(PlayerView *view, TransformVector *origin, TransformVector *end) {
    TransformVector delta;
    TransformVector *direction = &delta;
    s32 x = end->x;
    s32 y = end->y;
    s32 z = end->z;

    x -= origin->x;
    y -= origin->y;
    z -= origin->z;
    delta.x = x;
    direction->y = y;
    direction->z = z;
    setPlayerViewDirection(view, origin, direction);
}
