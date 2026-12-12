#include "entity_storage.h"
#include "gte_macros.h"
#include "map_tile_draw.h"
#include "quad_subdivision.h"

#include "terrain_visibility.h"

extern MapVertex *mapPacketVertices;
extern u8 *mapPacketStream;
extern u16 D_80089C28;
extern s32 gteNormalizeVec16To16(const MapVertex *in, MapVertex *out);

static inline const TileVisitOrder *tileVisitOrder(PlayerView *view) {
    MapVertex *axis = (MapVertex *)0x1f800000;
    s32 z, angle;
    axis->x = -view->view.m[6];
    axis->y = 0;
    axis->z = view->view.m[8];
    gteNormalizeVec16To16(axis, axis);
    z = (axis->z + 8) >> 4;
    if (z < -256) z = -256;
    if (z > 256) z = 256;
    angle = terrainYawAngles[z + 256];
    if (axis->x < 0)
        angle = 256 - angle;
    return &terrainTileVisitOrders[((u32)(angle + 2) >> 2) & 63];
}

static inline void storeHorizontalClipFlags(const s32 *screen, u8 *outside, u16 limit) {
    u16 x0 = (u16)screen[0], x1 = (u16)screen[1], x2 = (u16)screen[2];
    outside[0] = x0 > limit;
    outside[1] = x1 > limit;
    outside[2] = x2 > limit;
}

static inline void projectTileVertices(const MapVertex *vertices, s32 count) {
    s32 *screen = (s32 *)0x1f800000;
    s32 *depth = (s32 *)0x1f800130;
    u8 *outside = (u8 *)0x1f800260;
    u16 limit;

    /* RTPT always reads three vertices, including past the pool on a final
       partial batch. Shipped face indices only select declared vertices. */
    gte_ldv3_contiguous(vertices);
    gte_rtpt();
    limit = D_80089C28;
    for (;;) {
        gte_stsxy3_contiguous(screen);
        gte_stsz3_contiguous(depth);
        count -= 3;
        if (count <= 0)
            break;

        /* Check the stored coordinates while the GTE projects the next three. */
        vertices += 3;
        gte_ldv3_contiguous(vertices);
        gte_rtpt();
        storeHorizontalClipFlags(screen, outside, limit);
        screen += 3;
        depth += 3;
        outside += 3;
    }
    storeHorizontalClipFlags(screen, outside, limit);
}

static inline s32 signedMinimum(s32 value, s32 bound) {
    s32 difference = value - bound;
    return bound + (difference & (difference >> 31));
}

static inline s32 roomForFaces(const u8 *limit, const u8 *cursor) {
    return (s32)((u32)limit - (u32)cursor) >> 6;
}

static inline s32 drawTileGroup(const MapPacketGroup *group, s32 textureIndex,
                                u32 *table, u8 **cursor, u8 *limit, s32 last, s32 *remaining) {
    const s32 *screen = (const s32 *)0x1f800000;
    const s32 *depth = (const s32 *)0x1f800130;
    const s8 *outside = (const s8 *)0x1f800260;
    const MapVertex *vertices;
    const u8 *record;
    s32 room, faces = group->packetCount;
    if (!faces)
        return 1;
    faces = signedMinimum(*remaining, faces);
    room = roomForFaces(limit, *cursor);
    faces = signedMinimum(room, faces);
    if (!faces)
        return 0;
    vertices = mapPacketVertices + group->firstVertex;
    projectTileVertices(vertices, group->vertexCount);
    record = mapPacketStream + group->packetOffset;
    do {
        const MapPolygon *face = (const MapPolygon *)record;
        const GouraudMapQuad *shaded = (const GouraudMapQuad *)face;
        const FlatMapQuad *flat = (const FlatMapQuad *)face;
        s32 code = face->code, gouraud;
        s32 a = (s8)face->vertex[0], b = (s8)face->vertex[1], c = (s8)face->vertex[2], d;
        const TerrainFaceTexture *texture;
        u32 *packet = (u32 *)*cursor;
        s32 bucket, z, words, area, area2;
        u32 uv0, uv1;

        gouraud = code == 0x3c || code == 0x34;
        record += gouraud ? sizeof(GouraudMapQuad) : sizeof(FlatMapQuad);
        d = (code == 0x3c || code == 0x2c) ? (s8)face->vertex[3] : a;
        if (outside[a] && outside[b] && outside[c] && outside[d])
            continue;
        gte_ldsxy3_p_grouped(&screen[a], &screen[b], &screen[c]);
        gte_nclip();
        if (!(gouraud ? shaded->shading.flags.enabled : flat->enabled))
            continue;
        texture = (gouraud ? shaded->texture : flat->texture) + textureIndex;

        /* Retail writes the partial packet before the final winding and depth checks. */
        uv0 = texture->packed.uv0Clut;
        uv1 = texture->packed.uv1Page;
        packet[3] = uv0;
        if (code == 0x3c) {
            GouraudTexturedQuad *gt4 = (GouraudTexturedQuad *)packet;
            u16 uv2, uv3;

            gt4->vertex[1].texture.word = uv1;
            gte_stsxy3_gt(gt4);
            gte_stopz(area);
            gte_ldsxy0_p(&screen[d]);
            uv2 = texture->packed.uv2;
            uv3 = texture->packed.uv3;
            gt4->vertex[2].texture.halves.uv = uv2;
            gt4->vertex[3].texture.halves.uv = uv3;
            gte_nclip();
            z = (depth[a] + depth[b] + depth[c] + depth[d]) >> 4;
            gte_stopz(area2);
            if (z <= 0 || (area2 > 0 && area <= 0 && !shaded->shading.flags.doubleSided))
                continue;

            bucket = z + shaded->shading.flags.depthBias;
            bucket = signedMinimum(bucket, last);
            if (z < 320 && (s32)((u32)packet + 368) < (s32)limit) {
                *cursor = (u8 *)subdivideGouraudMapQuad(shaded, vertices, packet, &table[bucket]);
                goto subdivided;
            }
            gte_stsxy0(&gt4->vertex[3].screen);
            gt4->vertex[0].command.word = *(const u32 *)face;
            gt4->vertex[1].command.word = shaded->shading.otherColors[0];
            gt4->vertex[2].command.word = shaded->shading.otherColors[1];
            gt4->vertex[3].command.word = shaded->shading.otherColors[2];
            words = sizeof(*gt4) / sizeof(u32) - 1;
            goto linkPacket;
        }

        if (code == 0x2c) {
            TexturedQuad *ft4 = (TexturedQuad *)packet;
            u16 uv2, uv3;

            ft4->vertex[1].texture.word = uv1;
            gte_stsxy3_ft(ft4);
            gte_stopz(area);
            gte_ldsxy0_p(&screen[d]);
            uv2 = texture->packed.uv2;
            uv3 = texture->packed.uv3;
            ft4->vertex[2].texture.halves.uv = uv2;
            ft4->vertex[3].texture.halves.uv = uv3;
            gte_nclip();
            z = (depth[a] + depth[b] + depth[c] + depth[d]) >> 4;
            gte_stopz(area2);
            if (z <= 0 || (area2 > 0 && area <= 0 && !flat->doubleSided))
                continue;

            bucket = z + flat->depthBias;
            bucket = signedMinimum(bucket, last);
            if (z < 320 && (s32)((u32)packet + 288) < (s32)limit) {
                *cursor = (u8 *)subdivideFlatMapQuad(flat, vertices, packet, &table[bucket]);
                goto subdivided;
            }
            gte_stsxy0(&ft4->vertex[3].screen);
            ft4->command.color = *(const u32 *)face;
            words = sizeof(*ft4) / sizeof(u32) - 1;
            goto linkPacket;
        }

        if (gouraud) {
            GouraudTexturedTriangle *gt3 = (GouraudTexturedTriangle *)packet;
            gt3->vertex[1].texture.word = uv1;
            gte_stsxy3_gt(gt3);
            gte_stopz(area);
            gt3->vertex[2].texture.halves.uv = texture->packed.uv2;
        } else {
            TexturedTriangle *ft3 = (TexturedTriangle *)packet;
            ft3->vertex[1].texture.word = uv1;
            gte_stsxy3_ft(ft3);
            gte_stopz(area);
            ft3->vertex[2].texture.halves.uv = texture->packed.uv2;
        }
        z = (2 * depth[a] + depth[b] + depth[c]) >> 4;
        if (z <= 0 || (area <= 0 && !(gouraud ? shaded->shading.flags.doubleSided : flat->doubleSided)))
            continue;
        bucket = z + (gouraud ? shaded->shading.flags.depthBias : flat->depthBias);
        bucket = signedMinimum(bucket, last);
        packet[1] = *(const u32 *)face; /* First color and command in both triangle formats. */
        if (gouraud) {
            GouraudTexturedTriangle *gt3 = (GouraudTexturedTriangle *)packet;
            gt3->vertex[1].command.word = shaded->shading.otherColors[0];
            gt3->vertex[2].command.word = shaded->shading.otherColors[1];
        }
        words = (gouraud ? sizeof(GouraudTexturedTriangle) : sizeof(TexturedTriangle)) / sizeof(u32) - 1;
linkPacket:
        linkModelPacket(&table[bucket], packet, words);
        *cursor = (u8 *)(packet + words + 1);
        goto faceDrawn;

subdivided:
        room = roomForFaces(limit, *cursor);
        faces = signedMinimum(room, faces);
faceDrawn:
        --*remaining;
    } while (--faces > 0);
    return 1;
}

s32 func_80010B1C(u32 *table, u8 *cursor, s32 buckets, u8 *limit,
                  s32 remaining, PlayerView *view) {
    const TileVisitOrder *order = tileVisitOrder(view);
    s16 counts[4];
    const TileOffset *starts[4];
    s32 centerX, centerZ, pass;

    counts[0] = order->count[0];
    counts[1] = counts[2] = order->count[1];
    counts[3] = order->count[2];
    starts[0] = order->offsets;
    starts[1] = starts[2] = starts[0] + counts[0];
    starts[3] = starts[1] + counts[1];
    centerX = (view->position.x >> 10) + 32;
    centerZ = (view->position.z >> 10) + 32;
    for (pass = 0; pass < 4; ++pass) {
        const TileOffset *offset = starts[pass];
        s32 count = counts[pass];
        do {
            s32 x = centerX + (offset->xAndTexture >> 1);
            s32 z = centerZ + offset->z;
            s32 textureIndex = offset->xAndTexture & 1;
            ++offset;
            if ((u32)x < 64 && (u32)z < 64) {
                TileMap *map = activeTileMap;
                u16 index = map->grid[z][x];
                if (index != 0xffff) {
                    MapTile *tile = &map->tiles[index];
                    if (pass != 2) {
                        EntityHeader *entity = tile->drawHead;
                        while (entity) {
                            entity->draw((struct Entity *)(entity + 1), table, &cursor, limit, &view->view);
                            entity = entity->drawNext;
                        }
                    }
                    if (!drawTileGroup(&tile->groups[pass >> 1], textureIndex,
                                       table, &cursor, limit, buckets - 1, &remaining))
                        return remaining;
                }
            }
        } while (--count > 0);
    }
    return remaining;
}
