#ifndef TM3_ENTITY_LIST_H
#define TM3_ENTITY_LIST_H

#include "common.h"

struct Entity;
enum { COLLISION_CORNER_COUNT = 4 };
typedef struct {
    u8 reserved00[4];
    struct Entity *owner;
} CollisionCorner;

typedef struct AreaContactNode {
    struct Entity *entity;
    struct AreaContactNode *next;
} AreaContactNode;

typedef struct {
    AreaContactNode *contactHistory;
    struct Entity *corners[COLLISION_CORNER_COUNT];
} CollisionCornerGroup;

void releaseCollisionCorners(CollisionCornerGroup *group);
s32 insertUniqueEntity(AreaContactNode **head, struct Entity *entity);
void clearAreaContactHistory(AreaContactNode **head);

#endif
