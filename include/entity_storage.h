#ifndef TM3_ENTITY_STORAGE_H
#define TM3_ENTITY_STORAGE_H

#include "entity_spawn.h"

typedef void (*EntityCallback)(struct Entity *);

typedef void (*EntityDrawCallback)(struct Entity *, u32 *, u8 **, u8 *, Matrix *);

typedef struct {
    s32 payloadSize;
    s32 (*initialize)(struct Entity *, void *);
    EntityCallback update;
    EntityDrawCallback draw;
    EntityCallback destroy;
} EntityType;

typedef struct EntityHeader {
    s32 kind;
    struct EntityHeader *previous, *next;
    struct EntityHeader *drawNext, *collisionNext;
    s32 pendingRemoval, collisionRadius;
    s16 position[3];
    s32 hasCollisionHandler;
    EntityCallback update;
    EntityDrawCallback draw;
} EntityHeader;

/* The allocation stores one header immediately before its kind-specific payload. */
#define entityHeaderFromPayload(payload) ((EntityHeader *)(payload) - 1)
#define constEntityHeaderFromPayload(payload) ((const EntityHeader *)(payload) - 1)
#define entityPayloadFromHeader(header) ((struct Entity *)((header) + 1))

extern EntityHeader *activeEntityList, *attachedEntityList;

void prependEntityHeader(EntityHeader *node, EntityHeader **head);
void unlinkEntityHeader(EntityHeader *node, EntityHeader **head);
s32 entityListContainsHeader(EntityHeader *item, EntityHeader *head);
void clearAllEntities(void);
void destroyEntityHeader(EntityHeader *entity);
s32 isEntityPayloadRegistered(void *payload);
void destroyEntityList(EntityHeader **head);
void checkEntityGridCollisions(void);
void clearEntityTileLists(void);
void updateEntityList(EntityHeader *head);
void registerEntityInTile(EntityHeader *item);
void drawProjectedLine(struct Entity *, u32 *orderingTable, u8 **cursor, u8 *limit, Matrix *view);

#endif
