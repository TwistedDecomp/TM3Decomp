/* Both effect draws use the same projection, winding and packet layout.
 * The tinted path supplies a color argument. The other expands each face's
 * intensity to all three channels. PsyQ specializes the two entry points. */
#include "projection_scratchpad.h"
#include "ordering_table.h"
#include "effect_model.h"
#include "gte_macros.h"

enum {
    EFFECT_FACE_BUDGET = 52,  /* Reserve the maximum packet space per face. */
    EFFECT_MIN_BUCKET = 41,
    EFFECT_FT3 = 0x24,
    EFFECT_FT4 = 0x2C,
    EFFECT_SEMITRANS = 2,
    EFFECT_FT3_WORDS = sizeof(TexturedTriangle) / sizeof(u32) - 1,
    EFFECT_FT4_WORDS = sizeof(TexturedQuad) / sizeof(u32) - 1
};

/* Form the three addresses before loading any of the GTE screen registers. */
#define LOAD_FACE_SCREENS(screen, v0, v1, v2) { \
    s32 *p0 = &(screen)[v0]; \
    s32 *p1 = &(screen)[v1]; \
    s32 *p2 = &(screen)[v2]; \
    gte_ldsxy0_p(p0); \
    gte_ldsxy1_p(p1); \
    gte_ldsxy2_p(p2); \
}

/* The GPU follows 24-bit links. Each packet length counts words after its tag. */
#define CLAMP_EFFECT_BUCKET(bucket) do { \
    if ((bucket) >= orderingTableBucketCount) \
        (bucket) = orderingTableBucketCount - 1; \
} while (0)

#if EFFECT_MODEL_TINTED
s32 drawEffectModelTinted(const TerrainModel *model, const EffectModelFace *faces, const MapVertex *vertices,
                          s32 frame, u32 color, u32 *table, u8 **cursor, u8 *limit) {
#else
s32 drawEffectModelTextured(const TerrainModel *model, const EffectModelFace *faces, const MapVertex *vertices,
                            s32 frame, u32 *table, u8 **cursor, u8 *limit) {
#endif
    TexturedQuad *packet = (TexturedQuad *)*cursor;
    s32 *screen;
    s32 *depth;
    s32 *screenWrite;
    s32 *depthWrite;
    const EffectModelFace *face;
    const MapVertex *vertex;
    s32 i;

    if ((u32)packet + model->polygonCount * EFFECT_FACE_BUDGET >= (u32)limit)
        return 0;
    depth = MODEL_SCREEN_DEPTH;
    screenWrite = MODEL_SCREEN_XY - RTPT_VERTEX_COUNT;
    depthWrite = MODEL_SCREEN_DEPTH - RTPT_VERTEX_COUNT;
    screen = MODEL_SCREEN_XY;
    i = model->vertexCount;
    face = (const EffectModelFace *)((const u8 *)faces + model->polygonByteOffset);
    vertex = vertices + model->firstVertex;
    while (i > 0) {
        gte_ldv3_contiguous(vertex);
        depthWrite += RTPT_VERTEX_COUNT;
        screenWrite += RTPT_VERTEX_COUNT;
        gte_rtpt();
        i -= RTPT_VERTEX_COUNT;
        vertex += RTPT_VERTEX_COUNT;
        gte_stsxy3_contiguous(screenWrite);
        gte_stsz3_contiguous(depthWrite);
    }
    for (i = 0; i < model->polygonCount; i++) {
        const QuadTexture *texture;
        s32 v0, v1, v2;
        u8 code, doubleSided;
        s32 firstArea, secondArea, bucket;

        code = face->command;
        switch (code) {
        case EFFECT_FT4:
        case EFFECT_FT4 | EFFECT_SEMITRANS: {
            s32 v3;
            doubleSided = face->doubleSided;
            v0 = face->vertices[0];
            v1 = face->vertices[1];
            texture = &face->textures.texture[frame];
            v2 = face->vertices[2];
            LOAD_FACE_SCREENS(screen, v0, v1, v2);
            packet->vertex[0].texture.word = texture->uv0Clut;
            packet->vertex[1].texture.word = texture->uv1Page;
            gte_nclip();
            packet->vertex[0].screen = screen[v0];
            packet->vertex[1].screen = screen[v1];
            packet->vertex[2].screen = screen[v2];
            gte_stopz(firstArea);
            v3 = face->vertices[3];
            gte_ldsxy0_p(&screen[v3]);
            packet->vertex[2].texture.halves.uv = texture->uv2;
            packet->vertex[3].texture.halves.uv = texture->uv3;
            gte_nclip();
            bucket = depth[v0] + depth[v1] + depth[v2] + depth[v3];
            bucket >>= 4;
            gte_stopz(secondArea);
            /* The second triangle winds in the opposite order. */
            if ((!doubleSided && secondArea > 0 && firstArea <= 0) || bucket < EFFECT_MIN_BUCKET) {
                face++;
                break;
            }
#if EFFECT_MODEL_TINTED
            packet->command.color = color;
#else
            {
                u8 intensity = face->intensity;
                packet->command.bytes.blue = intensity;
                packet->command.bytes.green = intensity;
                packet->command.bytes.red = intensity;
            }
#endif
            {
                s32 fourthScreen = screen[v3];
                packet->command.bytes.code = code;
                packet->vertex[3].screen = fourthScreen;
            }
            CLAMP_EFFECT_BUCKET(bucket);
            *(u32 *)packet = (table[bucket] & 0xFFFFFF) | (EFFECT_FT4_WORDS << 24);
            table[bucket] = (u32)packet & 0xFFFFFF;
            face++;
            ++packet;
            *cursor = (u8 *)packet;
            break;
        }
        case EFFECT_FT3:
        case EFFECT_FT3 | EFFECT_SEMITRANS:
            doubleSided = face->doubleSided;
            v0 = face->vertices[0];
            v1 = face->vertices[1];
            texture = &face->textures.texture[frame];
            v2 = face->vertices[2];
            LOAD_FACE_SCREENS(screen, v0, v1, v2);
            packet->vertex[0].texture.word = texture->uv0Clut;
            packet->vertex[1].texture.word = texture->uv1Page;
            gte_nclip();
            /* The triangle path counts its first depth twice. */
            bucket = depth[v0] + depth[v1] + depth[v2] + depth[v0];
            bucket >>= 4;
            gte_stopz(firstArea);
            packet->vertex[2].texture.halves.uv = texture->uv2;
            if ((!doubleSided && firstArea <= 0) || bucket < EFFECT_MIN_BUCKET) {
                face++;
                break;
            }
            packet->vertex[0].screen = screen[v0];
            packet->vertex[1].screen = screen[v1];
            packet->vertex[2].screen = screen[v2];
#if EFFECT_MODEL_TINTED
            packet->command.color = color;
            packet->command.bytes.code = code;
#else
            {
                u8 intensity = face->intensity;
                packet->command.bytes.blue = intensity;
                packet->command.bytes.green = intensity;
                packet->command.bytes.red = intensity;
                packet->command.bytes.code = code;
            }
#endif
            CLAMP_EFFECT_BUCKET(bucket);
            *(u32 *)packet = (table[bucket] & 0xFFFFFF) | (EFFECT_FT3_WORDS << 24);
            table[bucket] = (u32)packet & 0xFFFFFF;
            face++;
            packet = (TexturedQuad *)((u8 *)packet + sizeof(TexturedTriangle));
            *cursor = (u8 *)packet;
            break;
        default:
            return 0;
        }
    }
    return 1;
}
