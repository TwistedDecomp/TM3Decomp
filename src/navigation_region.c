#include "navigation_map.h"

NavigationRegion *findNavigationRegion(s32 height) {
    s32 i;

    if (navigationMap.regionCount >= 2) {
        for (i = navigationMap.regionCount - 1; i >= 0; i--) {
            NavigationRegion *region = &navigationRegions[i];
            if (height < region->upperHeight && height >= region->lowerHeight)
                return region;
        }
    }
    return navigationRegions;
}
