#ifndef TM3_NAVIGATION_MAP_H
#define TM3_NAVIGATION_MAP_H

#include "navigation_point.h"

enum {
    NAV_NODE_TURBO = 3,
    NAV_NODE_TURBO_DIRECTION = 4,
    NAV_NODE_JUMP = 5
};

typedef struct {
    u16 cost;
    s16 neighbor;
} NavigationEdge;

typedef struct {
    s16 x, z;
    NavigationEdge *edges;
    u8 edgeCount, kind, region, enabled;
    u16 arrivalDistance, cost, reserved10, stamp;
    u8 depth, searchState;
    s16 parent, previous, next;
} NavigationNode;

typedef struct {
    u8 enabled, reserved01[3];
    u16 firstPoint, lastPoint;
} NavigationSlot;

typedef struct NavigationCell {
    u8 slotCount, nodeCount, hasChildren, shift;
    s16 x, z;
    s16 nodeCellIndex; /* Negative selects this cell's own node list. */
    s16 parent, children[4];
    u16 *slotIndices, *nodeIndices;
} NavigationCell;

typedef struct NavigationRegion {
    u8 reserved00[16];
    s16 upperHeight, lowerHeight;
    u16 field14, pointCount, slotCount, cellCount;
    NavigationPoint *points;
    NavigationSlot *slots;
    NavigationCell *cells;
} NavigationRegion;

typedef struct { s16 region, slot; } NavigationSlotIndex;
typedef struct { u8 *slotValues, *nodeValues; } NavigationState;

typedef struct {
    char name[16];
    s16 index, stateCount, slotCount, nodeCount;
    NavigationSlotIndex *slotIndices;
    u16 *nodeIndices;
    NavigationState *states;
} NavigationBinding;

typedef struct {
    char signature[8];
    u16 regionCount, nodeCount, edgeCount, bindingCount;
    NavigationNode *nodes;
    NavigationEdge *edgeData;
    NavigationBinding *bindings;
} NavigationMap;

typedef struct {
    NavigationRegion *region;
    NavigationPoint start;
    s16 endX, endZ;
    s32 dx, dz;
    s16 *intersection;
    u8 direction;
} NavigationQuery;

NavigationCell *findNavigationCell(NavigationRegion *region, NavigationCell *cell,
                              NavigationPoint point, NavigationCell *previous);

s32 intersectNavigationSlot(NavigationSlot *slot, NavigationQuery *query);
NavigationSlot *findNavigationSegmentHit(NavigationCell *cell, NavigationCell *previous, NavigationQuery *query);
NavigationSlot *traceNavigationSegment(NavigationRegion *region, NavigationCell *cell,
                              const s16 *start, const s16 *delta, s16 *intersection);

extern NavigationMap navigationMap;
extern NavigationRegion navigationRegions[];
extern s32 actorNavigationLoaded;

static inline const NavigationNode *navigationNodeAt(s32 index, const NavigationMap *map) {
    return (const NavigationNode *)((u32)index * sizeof(NavigationNode) + (u32)map->nodes);
}

s32 findTargetNavigationPath(s16 *path, s16 start, s16 target);
s32 findRoamingNavigationPath(s16 *path, s16 start, s16 length);
s32 findPickupNavigationPath(s16 *path, s16 *selectedPickup, s16 start);

s32 loadNavigationMap(u8 *data);
NavigationRegion *findNavigationRegion(s32 height);
void applyNavigationBindingState(s32 index, s32 state);

#endif
