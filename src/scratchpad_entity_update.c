#include "entity_storage.h"
#include "scratchpad_stack.h"

/* Saved main-RAM stack pointer while the entity lists run on scratchpad. */
void *savedEntityStackPointer = 0;
/* ASPSX uses GP-relative loads for these tentative declarations.
 * entity_storage.c supplies both initialized definitions. */
EntityHeader *activeEntityList, *attachedEntityList;

/* Consume the preceding frame's cells before the two lists repopulate them. */
void stepEntityListsAndCollisions(void) {
    SWITCH_TO_SCRATCHPAD_STACK(savedEntityStackPointer);
    checkEntityGridCollisions();
    clearEntityTileLists();
    updateEntityList(activeEntityList);
    updateEntityList(attachedEntityList);
    RESTORE_SAVED_STACK(savedEntityStackPointer);
}
