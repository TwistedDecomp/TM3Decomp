#include "octagonal_distance.h"

typedef struct {
    s16 x, y;
    u8 reserved[5];
    u8 flag;
} Point;

s32 distanceBetweenFlaggedPoints(const Point *a, const Point *b) {
    s32 horizontal, vertical;

    if (a->flag == 1 && b->flag == 1) {
        return 0;
    }
    horizontal = axisMagnitude(b->x - a->x);
    vertical = axisMagnitude(b->y - a->y);
    return octagonalDistance(horizontal, vertical);
}
