#ifndef TM3_NAVIGATION_POINT_H
#define TM3_NAVIGATION_POINT_H

#include "common.h"

enum { NAV_PATH_CAPACITY = 100 };

typedef struct {
    s16 x, z;
} NavigationPoint;

#endif
