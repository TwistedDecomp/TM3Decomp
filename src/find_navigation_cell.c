#include "navigation_map.h"

NavigationCell *findNavigationCell(NavigationRegion *region, NavigationCell *cell,
                              NavigationPoint point, NavigationCell *previous) {
    NavigationCell *child, *found;
    s32 size;

    if (cell->hasChildren) {
        child = &region->cells[cell->children[0]];
        if (child != previous) {
            found = findNavigationCell(region, child, point, 0);
            if (found) return found;
        }
        child = &region->cells[cell->children[1]];
        if (child != previous) {
            found = findNavigationCell(region, child, point, 0);
            if (found) return found;
        }
        child = &region->cells[cell->children[2]];
        if (child != previous) {
            found = findNavigationCell(region, child, point, 0);
            if (found) return found;
        }
        child = &region->cells[cell->children[3]];
        if (child != previous) {
            found = findNavigationCell(region, child, point, 0);
            if (found) return found;
        }
    } else {
        size = 0x10000 >> cell->shift;
        if (point.x >= cell->x && point.x < cell->x + size &&
            point.z >= cell->z && point.z < cell->z + size)
            return cell;
    }
    if (cell->parent >= 0 && previous) {
        child = &region->cells[cell->parent];
        return findNavigationCell(region, child, point, cell);
    }
    return 0;
}
