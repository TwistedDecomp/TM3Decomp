#include "entity_spawn.h"
#include "entity_storage.h"
#include "map_sprite.h"
#include "map_effect.h"

void updateMapSprite(struct Entity *entity) {
    MapSprite *sprite = (MapSprite *)entity;

    sprite->height += sprite->growth;
    if (sprite->growth >= 0) {
        sprite->width += 0x81;
    } else if (sprite->height < 0) {
        requestEntityRemoval(entity);
        return;
    }
    sprite->growth -= 16;
    if (sprite->ticks != -1 && --sprite->ticks < 0) {
        sprite->ticks = mapMaterials[sprite->variant].sprite.frameDelay;
        if (++sprite->frame >= mapMaterials[sprite->variant].sprite.frameCount)
            sprite->frame = 0;
        setMapSpriteFrame(sprite);
    }
}
