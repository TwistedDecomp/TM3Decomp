#include "entity_spawn.h"
#include "map_collision.h"
#include "falling_map_sprite.h"
#include "map_effect.h"

void updateFallingMapSprite(FallingMapSprite *sprite) {
    MapCollisionHit hit;

    setEffectPosition(&sprite->previous, sprite->position.x,
                      sprite->position.y, sprite->position.z);
    sprite->velocity.y += 2;
    addEffectPosition(&sprite->position, &sprite->velocity);

    if (traceMapSegment(&sprite->previous, &sprite->position, 3, &hit) == 1)
        requestEntityRemoval(sprite);

    if (sprite->ticks != -1 && --sprite->ticks < 0) {
        sprite->ticks = mapMaterials[sprite->variant].fallingSprite.frameDelay;
        if (++sprite->frame >= mapMaterials[sprite->variant].fallingSprite.frameCount)
            sprite->frame = 0;
        setFallingMapSpriteFrame(sprite);
    }
}
