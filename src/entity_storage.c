#include "heap_block.h"
#include "entity_dispatch.h"
#include "tracked_sound.h"

EntityHeader *activeEntityList = 0;
EntityHeader *attachedEntityList = 0;

struct Entity *spawnEntity(s32 kind, ...) {
    /* PsyQ passes these variadic words immediately after the saved kind. */
    char *arguments = (char *)&kind + sizeof(kind);
    EntityHeader *header = allocateHeapBlock(sizeof(EntityHeader) + entityTypes[kind].payloadSize);
    struct Entity *entity;
    EntityType *type;
    u32 otherKind;
    s16 *position;

    if (!header) {
        return 0;
    }

    header->drawNext = 0;
    header->collisionNext = 0;
    header->pendingRemoval = 0;
    header->kind = kind;
    header->update = entityTypes[kind].update;
    header->draw = entityTypes[kind].draw;
    header->collisionRadius = -1;
    position = header->position;
    header->position[0] = 0;
    position[1] = 0;
    position[2] = 0;
    header->hasCollisionHandler = 0;
    for (otherKind = 0; otherKind < ENTITY_KIND_COUNT; otherKind++) {
        if (lookupEntityCollisionHandler(header->kind, otherKind)) {
            header->hasCollisionHandler = 1;
            break;
        }
    }

    entity = entityPayloadFromHeader(header);
    type = entityTypes;
    if (type[kind].initialize && !type[kind].initialize(entity, arguments)) {
        freeHeapBlock(header);
        return 0;
    }
    if (kind != ENTITY_TRACKED_SOUND)
        prependEntityHeader(header, &activeEntityList);
    else
        prependEntityHeader(header, &attachedEntityList);
    return entityPayloadFromHeader(header);
}

void destroyEntityHeader(EntityHeader *entity) {
    EntityHeader *child;
    EntityHeader *next;
    EntityCallback destroy;
    EntityType *types = entityTypes;

    destroy = types[entity->kind].destroy;
    if (destroy)
        destroy(entityPayloadFromHeader(entity));

    if (entity->kind != ENTITY_TRACKED_SOUND) {
        unlinkEntityHeader(entity, &activeEntityList);
        child = attachedEntityList;
        while (child) {
            TrackedSound *sound = (TrackedSound *)entityPayloadFromHeader(child);
            next = child->next;
            if ((u32)sound->tracked - sizeof(EntityHeader) == (u32)entity)
                destroyEntityHeader(child);
            child = next;
        }
    } else {
        unlinkEntityHeader(entity, &attachedEntityList);
    }
    freeHeapBlock(entity);
}

s32 isEntityPayloadRegistered(void *payload) {
    EntityHeader *item = entityHeaderFromPayload(payload);
    s32 found = 0;
    if (entityListContainsHeader(item, activeEntityList) || entityListContainsHeader(item, attachedEntityList))
        found = 1;
    return found;
}
