#include "asset_slot.h"
#include "gpu_image.h"
#include "model_parts.h"
#include "tim_image.h"
#include "texture_page.h"

static inline s32 carTexturePageY(u16 page) {
    return ((page << 4) & 0x100) | ((page >> 2) & 0x200);
}

typedef struct {
    u32 color;
    TexturePlacement texture;
    struct { u8 u, v; } third, fourth;
    u8 vertices[4];
} CarTextureFace;

static inline void relocateFace(CarTextureFace *face, s32 dx, s32 dy) {
    u16 clut = face->texture.clut;
    u32 page;
    s32 oldX, oldY;
    s32 u = (clut & 63) << 4;
    s32 v = clut >> 6;

    face->texture.clut = GetClut(u + dx, v + dy);
    page = face->texture.texturePage;
    oldX = texturePageX(page);
    oldY = carTexturePageY(page);
    u = oldX + face->texture.u;
    u += dx;
    v = oldY + face->texture.v;
    v += dy;

    face->texture.texturePage = MAKE_TEXTURE_PAGE(page >> 7, page >> 5, oldX + dx, oldY + dy);
    page = face->texture.texturePage;
    face->texture.u = u - texturePageX(page);
    face->texture.v = v - carTexturePageY(page);
    u = oldX + face->texture.nextU;
    u += dx;
    v = oldY + face->texture.nextV;
    v += dy;
    face->texture.nextU = u - texturePageX(page);
    face->texture.nextV = v - carTexturePageY(page);
    u = oldX + face->third.u;
    u += dx;
    v = oldY + face->third.v;
    v += dy;
    face->third.u = u - texturePageX(page);
    face->third.v = v - carTexturePageY(page);
    u = oldX + face->fourth.u;
    u += dx;
    v = oldY + face->fourth.v;
    v += dy;
    face->fourth.u = u - texturePageX(page);
    face->fourth.v = v - carTexturePageY(page);
}

void relocateCarModelTextures(CarAssetHeader *asset, u16 oldX, u16 oldY, u16 x, u16 y) {
    s32 dx = x - oldX;
    s32 dy = y - oldY;
    s32 slot;

    for (slot = 0; slot < 3; ++slot) {
        CarModelSection *section;
        PartList *list;
        CarTextureFace *face;
        s32 i;
        const s32 *offsets = (const s32 *)(slot * sizeof(s32) + (u32)asset->offsets);

        if (offsets[CAR_MODEL_HIGH] == offsets[CAR_MODEL_MEDIUM])
            continue;
        section = (CarModelSection *)(offsets[CAR_MODEL_HIGH] + (u32)asset);
        list = (PartList *)((u8 *)section + section->partListOffset);
        face = (CarTextureFace *)&list->parts[list->count];
        for (i = 0; i < list->faceCount; ++i) {
            relocateFace(&face[i], dx, dy);
        }
    }
}
