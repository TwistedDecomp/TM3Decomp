#include "terrain_faces.h"
#include "gte_macros.h"

typedef struct {
    u32 xy;
    QuadUV uv;
    u16 pad;
} SubdivFlatPoint;

typedef struct {
    u32 tag;
    GpuColorCommand color;
    u32 xy0;
    u16 uv0, clut;
    u32 xy1;
    u16 uv1, page;
    u32 xy2;
    u16 uv2, pad2;
    u32 xy3;
    u16 uv3, pad3;
} SubdivFT4;

typedef struct {
    u32 tag;
    GpuColorCommand color;
    u32 xy0;
    u16 uv0, clut;
    u32 xy1;
    u16 uv1, page;
    u32 xy2;
    u16 uv2, pad2;
} SubdivFT3;

extern const s32 flatQuadIndices[4][4];
extern const s32 flatTriangleIndices[4][3];

static inline void avgVert(MapVertex *dst, const MapVertex *a, const MapVertex *b) {
    s32 x = (a->x + b->x) / 2;
    s32 y = (a->y + b->y) / 2;
    s32 z = (a->z + b->z) / 2;
    dst->x = x;
    dst->y = y;
    dst->z = z;
}

u32 *subdivideFlatMapQuad(const FlatMapQuad *face, const MapVertex *vertices, u32 *packet, u32 *head) {
    MapVertex *mid0 = (MapVertex *)0x1F8002AC;
    MapVertex *mid1 = (MapVertex *)0x1F8002B4;
    MapVertex *mid2 = (MapVertex *)0x1F8002BC;
    MapVertex *mid3;
    MapVertex *mid4;
    SubdivFlatPoint *grid;
    s32 i0 = face->polygon.vertex[0];
    s32 i1 = face->polygon.vertex[1];
    s32 i2 = face->polygon.vertex[2];
    s32 i3 = face->polygon.vertex[3];
    const MapVertex *v0 = &vertices[i0];
    const MapVertex *v1 = &vertices[i1];
    const MapVertex *v2 = &vertices[i2];
    const MapVertex *v3 = &vertices[i3];
    const TerrainFaceTexture *tex;
    u32 color;
    s32 i;
    SubdivFlatPoint *p0, *p1, *p2, *p3;

    avgVert(mid0, v0, v1);
    avgVert(mid1, v2, v3);
    mid2->x = (mid0[0].x + mid0[1].x) / 2;
    mid2->y = (mid0[0].y + mid0[1].y) / 2;
    mid2->z = (mid0[0].z + mid0[1].z) / 2;

    gte_ldv3_six_m(mid0);
    gte_rtpt();

    grid = (SubdivFlatPoint *)0x1F8002D4;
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

    *(u16 *)&grid[0].uv = *(const u16 *)&tex->corners.first;
    *(u16 *)&grid[1].uv = *(const u16 *)&tex->corners.second;
    *(u16 *)&grid[2].uv = *(const u16 *)&tex->corners.third;
    *(u16 *)&grid[3].uv = *(const u16 *)&tex->corners.fourth;

    grid[4].uv.u = (grid[0].uv.u + grid[1].uv.u) >> 1;
    grid[4].uv.v = (grid[0].uv.v + grid[1].uv.v) >> 1;
    grid[7].uv.u = (grid[0].uv.u + grid[2].uv.u) >> 1;
    grid[7].uv.v = (grid[0].uv.v + grid[2].uv.v) >> 1;
    grid[5].uv.u = (grid[2].uv.u + grid[3].uv.u) >> 1;
    grid[5].uv.v = (grid[2].uv.v + grid[3].uv.v) >> 1;
    grid[6].uv.u = (grid[4].uv.u + grid[5].uv.u) >> 1;
    grid[6].uv.v = (grid[4].uv.v + grid[5].uv.v) >> 1;
    grid[8].uv.u = (grid[1].uv.u + grid[3].uv.u) >> 1;
    grid[8].uv.v = (grid[1].uv.v + grid[3].uv.v) >> 1;

    color = *(const u32 *)&face->polygon;

    for (i = 0; i < 4; i++) {
        SubdivFT4 *p = (SubdivFT4 *)packet;
        const s32 *idx = flatQuadIndices[i];

        p0 = &grid[idx[0]];
        p1 = &grid[idx[1]];
        p2 = &grid[idx[2]];
        p3 = &grid[idx[3]];

        p->uv0 = *(u16 *)&p0->uv;
        p->uv1 = *(u16 *)&p1->uv;
        p->uv2 = *(u16 *)&p2->uv;
        p->uv3 = *(u16 *)&p3->uv;
        p->xy0 = p0->xy;
        p->xy1 = p1->xy;
        p->xy2 = p2->xy;
        p->xy3 = p3->xy;
        p->color.word = color;
        p->color.bytes.code = 0x2C;
        p->page = tex->corners.page;
        p->clut = tex->corners.clut;
        p->tag = (*head & 0xFFFFFF) | (9 << 24);
        *head = (u32)p & 0xFFFFFF;
        packet += 10;
    }

    for (i = 0; i < 4; i++) {
        SubdivFT3 *p = (SubdivFT3 *)packet;
        const s32 *idx = flatTriangleIndices[i];

        p0 = &grid[idx[0]];
        p1 = &grid[idx[1]];
        p2 = &grid[idx[2]];

        p->uv0 = *(u16 *)&p0->uv;
        p->uv1 = *(u16 *)&p1->uv;
        p->uv2 = *(u16 *)&p2->uv;
        p->xy0 = p0->xy;
        p->xy1 = p1->xy;
        p->xy2 = p2->xy;
        p->color.word = color;
        p->color.bytes.code = 0x24;
        p->page = tex->corners.page;
        p->clut = tex->corners.clut;
        p->tag = (*head & 0xFFFFFF) | (7 << 24);
        *head = (u32)p & 0xFFFFFF;
        packet += 8;
    }

    return packet;
}
