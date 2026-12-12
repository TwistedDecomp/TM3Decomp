#include "terrain_background.h"
#include "cheat_codes.h"
#include "disc_file.h"
#include "battle_state.h"
#include "map_settings.h"
#include "navigation_map.h"
#include "map_sprite_appearance.h"
#include "tim_image.h"
#include "effect_model.h"

typedef struct {
    u32 tileMap, textures, settings, navigation;
    u32 environment, geometry, spriteFrames, renderData;
} TerrainOffsets;

extern MapSettings defaultMapSettings;

extern void rebaseTileMap(TileMap *tileMap);

/* A frame slot holds a file offset until relocation gives it a PS1 address. */
#define RELOCATE_FRAME(slot, base) { \
    if (!((slot).offset & 0x80000000u)) \
        (slot).offset += (u32)(base); \
}

static inline void *terrainSection(TerrainOffsets *file, u32 offset) {
    return (u8 *)file + offset;
}

s32 prepareTerrain(void *data, s32 fileSize) {
    TerrainOffsets *offsets = data;
    TerrainGeometry *geometry;
    TerrainSpriteFrames *sprites;
    TerrainRenderData *render;
    MapSpriteFrame *frames;
    s32 i, frame;
    s32 record;
    void *section;

    rebaseTileMap(terrainSection(offsets, offsets->tileMap));
    terrainTexturePlacements = terrainSection(offsets, offsets->textures);
    if (gBattleState.battleMode == 2 ||
        (gBattleState.eliminationMode == 1 && isCheatEnabled(CHEAT_MENU_ARENA))) {
        frames = (MapSpriteFrame *)(terrainTexturePlacements + TERRAIN_EXTENDED_PLACEMENT_COUNT);
        menuTexturePlacements = terrainTexturePlacements + TERRAIN_PLACEMENT_COUNT;
    } else {
        frames = (MapSpriteFrame *)(terrainTexturePlacements + TERRAIN_PLACEMENT_COUNT);
    }
    mapSpriteFrames = frames;
    if (gBattleState.eliminationMode == 1) {
        for (i = CHEAT_MENU_ARENA; i <= CHEAT_WAREHOUSE_ARENA; ++i) {
            if (isCheatEnabled(i))
                clearCheat(i);
        }
    }

    if (offsets->settings != offsets->navigation) {
        activeMapSettings = terrainSection(offsets, offsets->settings);
    } else {
        activeMapSettings = &defaultMapSettings;
    }
    loadNavigationMap(terrainSection(offsets, offsets->navigation));
    bindTerrainBackground(offsets->environment == offsets->geometry
        ? 0 : terrainSection(offsets, offsets->environment));

    geometry = terrainSection(offsets, offsets->geometry);
    geometry->polygons = (TerrainPolygon *)(geometry + 1);
    geometry->vertices = (MapVertex *)(geometry->polygons + geometry->polygonCount);
    terrainGeometry = geometry;

    section = terrainSection(offsets, offsets->spriteFrames);
    sprites = section;
    terrainSpriteFrames = sprites;
    sprites->data = (u8 *)(sprites + 1);
    for (record = 0; record < 6; ++record) {
        for (frame = 0; frame < 24; ++frame) {
            RELOCATE_FRAME(sprites->sets[record].frames[frame], sprites->data);
        }
    }
    terrainEffectFrameSets = terrainSpriteFrames->sets;

    section = terrainSection(offsets, offsets->renderData);
    render = section;
    terrainRenderData = render;
    render->faces = (EffectModelFace *)(render + 1);
    render->vertices = (MapVertex *)(render->faces + render->faceCount);
    render->data = (u8 *)(render->vertices + render->vertexCount);
    record = 0;
    if (record < render->faceCount) {
        TerrainRenderData *table = render;
        do {
            EffectModelFace *face = &table->faces[record];
            RELOCATE_FRAME(face->textures, table->data);
            ++record;
        } while (record < table->faceCount);
    }

    record = 0;
    render = terrainRenderData;
    do {
        /* The file loader visits set 3 before the other seven sets. */
        RELOCATE_FRAME(render->sets[3].frames[record], render->data);
        RELOCATE_FRAME(render->sets[0].frames[record], render->data);
        RELOCATE_FRAME(render->sets[1].frames[record], render->data);
        RELOCATE_FRAME(render->sets[2].frames[record], render->data);
        RELOCATE_FRAME(render->sets[4].frames[record], render->data);
        RELOCATE_FRAME(render->sets[5].frames[record], render->data);
        RELOCATE_FRAME(render->sets[6].frames[record], render->data);
        RELOCATE_FRAME(render->sets[7].frames[record], render->data);
        ++record;
    } while (record < 24);
    return fileSize;
}
