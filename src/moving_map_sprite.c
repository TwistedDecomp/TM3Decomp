#include "entity_spawn.h"
#include "entity_storage.h"
#include "moving_map_sprite.h"
#include "map_effect.h"

void updateMovingMapSprite(struct Entity *entity) {
    MovingMapSprite *sprite = (MovingMapSprite *)entity;
    s32 fade = 14;

    addEffectPosition(&sprite->position, &sprite->velocity);
    if (sprite->growing) {
        sprite->height += 0x81;
        sprite->width += 0x101;
        if (sprite->height >= 0x500)
            sprite->growing = 0;
    } else if (mapMaterials[sprite->variant].mode == 0) {
        if (sprite->appearance.bytes.red <= fade) {
            requestEntityRemoval(entity);
            return;
        }
        sprite->appearance.bytes.red -= fade;
        sprite->appearance.bytes.green -= fade;
        sprite->appearance.bytes.blue -= fade;
    } else {
        sprite->height >>= 2;
        sprite->width >>= 2;
        if (!sprite->height || !sprite->width) {
            requestEntityRemoval(entity);
            return;
        }
    }
    if (sprite->ticks != -1 && --sprite->ticks < 0) {
        sprite->ticks = mapMaterials[sprite->variant].movingSprite.frameDelay;
        if (++sprite->frame >= mapMaterials[sprite->variant].movingSprite.frameCount)
            sprite->frame = 0;
        setMovingMapSpriteFrame(sprite);
    }
}
