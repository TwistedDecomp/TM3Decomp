#include "map_sprite.h"
#include "map_effect.h"

void setMapSpriteFrame(MapSprite *sprite) {
    s32 index = mapMaterials[sprite->variant].sprite.firstFrame + sprite->frame;
    const MapSpriteFrame *frame = MAP_SPRITE_FRAME_AT(index);

    sprite->appearance.bytes.clut = frame->clut;
    sprite->appearance.bytes.page = frame->page;
    SET_MAP_SPRITE_UV(sprite, index, frame);
}
