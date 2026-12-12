#include "game_random.h"
#include "entity_spawn.h"
#include "octagonal_distance.h"
#include "rotating_quad.h"
#include "battle_state.h"
#include "contact_points.h"

extern s32 overlayTintIndex;

#define SET_POINT(out, X, Y, Z) { \
    __typeof__(out) dest = (out); \
    s32 x = (X), y = (Y), z = (Z); \
    dest->x = x; \
    dest->y = y; \
    dest->z = z; \
}

#define READ_ENTITY_POSITION(out, entity) { \
    const s16 *p = ((EntityHeader *)(entity))[-1].position; \
    SET_POINT(out, p[0], p[1], p[2]); \
}

void updateRotatingQuad(RotatingQuad *quad) {
    MapVertex center, position;
    s32 impulse[3], selected, i;

    if (quad->owner) {
        READ_ENTITY_POSITION(&center, quad->owner);
        SET_POINT((EffectPosition *)entityHeaderFromPayload(quad)->position,
                  center.x, center.y, center.z);
        if (!isBattleVehicleRegistered(quad->owner)) {
            requestEntityRemoval(quad);
            return;
        }
    } else if ((nextGameRandom() & 3) == 3) {
        overlayTintIndex = 1;
    } else {
        overlayTintIndex = 0;
    }

    READ_ENTITY_POSITION(&center, quad);
    for (i = 0; i < gBattleState.vehicleCount; i++) {
        BattleVehicle *target = gBattleState.vehicles[i];
        s32 distance, slot;
        RibbonEffect *link;

        if (target == quad->owner)
            continue;
        READ_ENTITY_POSITION(&position, target);
        distance = approximateDistance3D(position.x - center.x, position.y - center.y,
                                 position.z - center.z);
        link = findRibbonForVehicle(quad, target, &selected);
        if (distance < quad->range) {
            if (link)
                continue;
            if (!quad->owner && position.y <= center.y)
                continue;
            slot = findReusableRibbonSlot(quad);
            if (slot == -1) {
                requestEntityRemoval(quad);
                return;
            }
            if (quad->links[slot]) {
                quad->links[slot]->target = (struct Entity *)target;
            } else {
                quad->links[slot] = (RibbonEffect *)spawnEntity(ENTITY_TEXTURED_RIBBON, quad, target, quad->ribbonDamage);
                quad->linkCount++;
            }
            {
                s32 *delta = impulse;
                s32 y = quad->impulseY;
                delta[0] = 0;
                delta[1] = y;
                delta[2] = 0;
                applyContactImpulse((u8 *)target, delta);
            }
        } else if (link) {
            if (quad->linkCount >= 2) {
                requestEntityRemoval(link);
                quad->links[selected] = 0;
                quad->linkCount--;
            } else {
                quad->links[selected]->target = 0;
            }
        }
    }

    if (++quad->frameTicks >= 3) {
        if (++quad->frame >= quad->textures->count)
            quad->frame = 0;
        quad->frameTicks = 0;
    }
    quad->angle += 0x100;
    if (quad->angle > 0x1000)
        quad->angle -= 0x1000;
    if (++quad->age > quad->lifetime)
        requestEntityRemoval(quad);
}
