#include "terrain_faces.h"
#include "gte_macros.h"

typedef union {
    QuadUV b;
    u16 h;
} SubdivUV;

typedef union {
    struct {
        u8 r, g, b, code;
    } c;
    u32 w;
} SubdivColor;

typedef struct {
    u32 xy;
    SubdivUV uv;
    u16 pad;
    SubdivColor col;
} SubdivGouraudPoint;

typedef struct {
    u32 tag;
    GpuColorCommand c0;
    u32 xy0;
    u16 uv0, clut;
    u32 c1, xy1;
    u16 uv1, page;
    u32 c2, xy2;
    u16 uv2, pad2;
    u32 c3, xy3;
    u16 uv3, pad3;
} SubdivGT4;

typedef struct {
    u32 tag;
    GpuColorCommand c0;
    u32 xy0;
    u16 uv0, clut;
    u32 c1, xy1;
    u16 uv1, page;
    u32 c2, xy2;
    u16 uv2, pad2;
} SubdivGT3;

extern const s32 gouraudQuadIndices[4][4];
extern const s32 gouraudTriangleIndices[4][3];

static inline void avgVert(MapVertex *dst, const MapVertex *a, const MapVertex *b) {
    s32 x = (a->x + b->x) / 2;
    s32 y = (a->y + b->y) / 2;
    s32 z = (a->z + b->z) / 2;
    dst->x = x;
    dst->y = y;
    dst->z = z;
}

u32 *subdivideGouraudMapQuad(const GouraudMapQuad *face, const MapVertex *vertices, u32 *packet, u32 *head) {
    MapVertex *mid0 = (MapVertex *)0x1F8002AC;
    MapVertex *mid1 = (MapVertex *)0x1F8002B4;
    MapVertex *mid2 = (MapVertex *)0x1F8002BC;
    MapVertex *mid3;
    MapVertex *mid4;
    SubdivGouraudPoint *grid;
    s32 i0 = face->polygon.vertex[0];
    s32 i1 = face->polygon.vertex[1];
    s32 i2 = face->polygon.vertex[2];
    s32 i3 = face->polygon.vertex[3];
    const MapVertex *v0 = &vertices[i0];
    const MapVertex *v1 = &vertices[i1];
    const MapVertex *v2 = &vertices[i2];
    const MapVertex *v3 = &vertices[i3];
    const TerrainFaceTexture *tex;
    s32 i;
    SubdivGouraudPoint *p0, *p1, *p2, *p3;

    avgVert(mid0, v0, v1);
    avgVert(mid1, v2, v3);
    mid2->x = (mid0[0].x + mid0[1].x) / 2;
    mid2->y = (mid0[0].y + mid0[1].y) / 2;
    mid2->z = (mid0[0].z + mid0[1].z) / 2;

    gte_ldv3_six_m(mid0);
    gte_rtpt();

    grid = (SubdivGouraudPoint *)0x1F8002D4;
    mid3 = (MapVertex *)0x1F8002C4;
    mid4 = (MapVertex *)0x1F8002CC;
    avgVert(mid3, v0, v2);
    avgVert(mid4, v1, v3);

    gte_stsxy0(&grid[4].xy);
    gte_stsxy1(&grid[5].xy);
    gte_stsxy2(&grid[6].xy);

    gte_ldv2_contiguous((MapVertex *)0x1F8002C4);
    gte_rtpt();

    tex = face->texture;
    grid[0].xy = ((const u32 *)0x1F800000)[i0];
    grid[1].xy = ((const u32 *)0x1F800000)[i1];
    grid[2].xy = ((const u32 *)0x1F800000)[i2];
    grid[3].xy = ((const u32 *)0x1F800000)[i3];

    gte_stsxy0(&grid[7].xy);
    gte_stsxy1(&grid[8].xy);

    grid[0].uv.h = *(const u16 *)&tex->corners.first;
    grid[1].uv.h = *(const u16 *)&tex->corners.second;
    grid[2].uv.h = *(const u16 *)&tex->corners.third;
    grid[3].uv.h = *(const u16 *)&tex->corners.fourth;

    grid[4].uv.b.u = (grid[0].uv.b.u + grid[1].uv.b.u) >> 1;
    grid[4].uv.b.v = (grid[0].uv.b.v + grid[1].uv.b.v) >> 1;
    grid[7].uv.b.u = (grid[0].uv.b.u + grid[2].uv.b.u) >> 1;
    grid[7].uv.b.v = (grid[0].uv.b.v + grid[2].uv.b.v) >> 1;
    grid[5].uv.b.u = (grid[2].uv.b.u + grid[3].uv.b.u) >> 1;
    grid[5].uv.b.v = (grid[2].uv.b.v + grid[3].uv.b.v) >> 1;
    grid[6].uv.b.u = (grid[4].uv.b.u + grid[5].uv.b.u) >> 1;
    grid[6].uv.b.v = (grid[4].uv.b.v + grid[5].uv.b.v) >> 1;
    grid[8].uv.b.u = (grid[1].uv.b.u + grid[3].uv.b.u) >> 1;
    grid[8].uv.b.v = (grid[1].uv.b.v + grid[3].uv.b.v) >> 1;

    grid[0].col.w = *(const u32 *)&face->polygon;
    grid[1].col.w = face->shading.otherColors[0];
    grid[2].col.w = face->shading.otherColors[1];
    grid[3].col.w = face->shading.otherColors[2];

    grid[4].col.c.r = (grid[0].col.c.r + grid[1].col.c.r) >> 1;
    grid[4].col.c.g = (grid[0].col.c.g + grid[1].col.c.g) >> 1;
    grid[4].col.c.b = (grid[0].col.c.b + grid[1].col.c.b) >> 1;
    grid[5].col.c.r = (grid[2].col.c.r + grid[3].col.c.r) >> 1;
    grid[5].col.c.g = (grid[2].col.c.g + grid[3].col.c.g) >> 1;
    grid[5].col.c.b = (grid[2].col.c.b + grid[3].col.c.b) >> 1;
    grid[6].col.c.r = (grid[4].col.c.r + grid[5].col.c.r) >> 1;
    grid[6].col.c.g = (grid[4].col.c.g + grid[5].col.c.g) >> 1;
    grid[6].col.c.b = (grid[4].col.c.b + grid[5].col.c.b) >> 1;
    grid[7].col.c.r = (grid[0].col.c.r + grid[2].col.c.r) >> 1;
    grid[7].col.c.g = (grid[0].col.c.g + grid[2].col.c.g) >> 1;
    grid[7].col.c.b = (grid[0].col.c.b + grid[2].col.c.b) >> 1;
    grid[8].col.c.r = (grid[1].col.c.r + grid[3].col.c.r) >> 1;
    grid[8].col.c.g = (grid[1].col.c.g + grid[3].col.c.g) >> 1;
    grid[8].col.c.b = (grid[1].col.c.b + grid[3].col.c.b) >> 1;

    for (i = 0; i < 4; i++) {
        SubdivGT4 *p = (SubdivGT4 *)packet;
        const s32 *idx = gouraudQuadIndices[i];

        p0 = &grid[idx[0]];
        p1 = &grid[idx[1]];
        p2 = &grid[idx[2]];
        p3 = &grid[idx[3]];

        p->uv0 = p0->uv.h;
        p->uv1 = p1->uv.h;
        p->uv2 = p2->uv.h;
        p->uv3 = p3->uv.h;
        p->xy0 = p0->xy;
        p->xy1 = p1->xy;
        p->xy2 = p2->xy;
        p->xy3 = p3->xy;
        p->c0.word = p0->col.w;
        p->c1 = p1->col.w;
        p->c2 = p2->col.w;
        p->c3 = p3->col.w;
        p->c0.bytes.code = 0x3C;
        p->page = tex->corners.page;
        p->clut = tex->corners.clut;
        p->tag = (*head & 0xFFFFFF) | (12 << 24);
        *head = (u32)p & 0xFFFFFF;
        packet += 13;
    }

    for (i = 0; i < 4; i++) {
        SubdivGT3 *p = (SubdivGT3 *)packet;
        const s32 *idx = gouraudTriangleIndices[i];

        p0 = &grid[idx[0]];
        p1 = &grid[idx[1]];
        p2 = &grid[idx[2]];

        p->uv0 = p0->uv.h;
        p->uv1 = p1->uv.h;
        p->uv2 = p2->uv.h;
        p->xy0 = p0->xy;
        p->xy1 = p1->xy;
        p->xy2 = p2->xy;
        p->c0.word = p0->col.w;
        p->c1 = p1->col.w;
        p->c2 = p2->col.w;
        p->c0.bytes.code = 0x34;
        p->page = tex->corners.page;
        p->clut = tex->corners.clut;
        p->tag = (*head & 0xFFFFFF) | (9 << 24);
        *head = (u32)p & 0xFFFFFF;
        packet += 10;
    }

    return packet;
}
