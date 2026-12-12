#include "tile_map.h"
#include "entity_dispatch.h"
#include "gte_macros.h"
#include "lo_multiply.h"

/* ASPSX uses a GP-relative load for this tentative declaration.
 * collision_cells.c supplies the initialized definition. */
MapTile *activeCollisionCells;

void checkEntityGridCollisions(void) {
    MapTile *cell;
    EntityHeader *first, *second;
    s32 neighbor;

    for (cell = activeCollisionCells; cell; cell = cell->nextCollisionCell) {
        for (first = cell->collisionHead; first; first = first->collisionNext) {
            second = first->collisionNext;
            neighbor = 0;
            goto check_second;
            do {
                MapTile *nb = cell->neighbors[neighbor];
                second = nb ? nb->collisionHead : 0;
                neighbor++;
            check_second:
                while (second) {
                    s32 dx = first->position[0];
                    s32 dy = first->position[1];
                    s32 dz = first->position[2];
                    s32 r1, r2, sum, radiusSq;

                    dx -= second->position[0];
                    dy -= second->position[1];
                    dz -= second->position[2];
                    r2 = second->collisionRadius;
                    r1 = first->collisionRadius;
                    sum = (s32)((u32)r1 + (u32)r2);
                    START_SQUARE_LO(sum);

                    gte_ldir1(dx);
                    gte_ldir2(dy);
                    gte_ldir3(dz);
                    gte_sqr0();
                    if (r1 >= 0 && r2 >= 0) {
                        s32 sx;
                        gte_stmac1(sx);
                        gte_stmac2(dy);
                        gte_stmac3(dz);
                        READ_LO(radiusSq);
                        if ((s32)((u32)sx + (u32)dy + (u32)dz) < radiusSq) {
                            dispatchEntityCollision(first, second);
                        }
                    }
                    second = second->collisionNext;
                }
            } while (neighbor < 4);
        }
    }
}
