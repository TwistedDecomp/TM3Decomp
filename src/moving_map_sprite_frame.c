#include "moving_map_sprite.h"
#include "map_effect.h"
#include "texture_page.h"

typedef union {
    u16 word;
    struct {
        u16 column : 4;
        u16 rowLow : 1;
        u16 blend : 2;
        u16 format : 2;
        u16 reserved : 2;
        u16 rowHigh : 1;
        u16 unused : 4;
    } bits;
} SpriteTexturePage;

static inline SpriteTexturePage decodeTexturePage(u32 packed) {
    SpriteTexturePage page;
    page.word = packed;
    return page;
}

static inline u16 additiveTexturePage(const MapSpriteFrame *frame) {
    u16 original = frame->page;
    SpriteTexturePage page = decodeTexturePage(original);
    u16 format = (original & 0x180) >> 7;
    u16 x = texturePageX(page.word);

    return MAKE_TEXTURE_PAGE(format, 1, x,
                             (u32)(page.bits.rowLow * 256 + ((page.word >> 2) & 0x200)));
}

void setMovingMapSpriteFrame(MovingMapSprite *sprite) {
    s32 index = mapMaterials[sprite->variant].movingSprite.firstFrame + sprite->frame;
    const MapSpriteFrame *frame = MAP_SPRITE_FRAME_AT(index);

    sprite->appearance.bytes.clut = frame->clut;
    if (mapMaterials[sprite->variant].mode == 0)
        sprite->appearance.bytes.page = additiveTexturePage(frame);
    else
        sprite->appearance.bytes.page = frame->page;
    SET_MAP_SPRITE_UV(sprite, index, &mapSpriteFrames[index]);
}
