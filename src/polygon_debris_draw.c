#include "psyq_matrix.h"
#include "polygon_debris.h"
#include "ordering_table.h"
#include "gte_macros.h"

void drawPolygonDebris(PolygonDebris *debris, u32 *table, u8 **cursor, u8 *limit, Matrix *view) {
    Matrix combined;
    u8 *packet = *cursor;
    const u32 *m;
    s32 depth;

    if ((u32)packet + sizeof(GouraudTexturedQuad) >= (u32)limit)
        return;

    PushMatrix();
    CompMatrix(view, &debris->motion.transform, &combined);
    m = (const u32 *)&combined;
    gte_SetRotTransMatrix(&combined);
    gte_ldv3_contiguous(debris->corners);
    gte_rtpt();

    switch (debris->packet.flat.command.bytes.code) {
    case 0x3C: {
        *(GouraudTexturedQuad *)packet = debris->packet.shaded;
        gte_avsz3();
        gte_stsxy3(&((GouraudTexturedQuad *)packet)->vertex[0].screen,
                   &((GouraudTexturedQuad *)packet)->vertex[1].screen,
                   &((GouraudTexturedQuad *)packet)->vertex[2].screen);
        gte_stotz(depth);
        gte_ldv0(&debris->corners[3]);
        gte_rtps();
        if (depth <= 0) {
            PopMatrix();
            return;
        }
        if (depth >= orderingTableBucketCount)
            depth = orderingTableBucketCount - 1;
        gte_stsxy(&((GouraudTexturedQuad *)packet)->vertex[3].screen);
        {
            u32 *ot = (u32 *)((depth << 2) + (u32)table);
            *(u32 *)packet = (*ot & 0xFFFFFF) | (12 << 24);
            *ot = (u32)packet & 0xFFFFFF;
        }
        packet += sizeof(GouraudTexturedQuad);
        break;
    }
    case 0x34: {
        *(GouraudTexturedTriangle *)packet = debris->packet.shadedTriangle;
        gte_avsz3();
        gte_stsxy3(&((GouraudTexturedTriangle *)packet)->vertex[0].screen,
                   &((GouraudTexturedTriangle *)packet)->vertex[1].screen,
                   &((GouraudTexturedTriangle *)packet)->vertex[2].screen);
        gte_stotz(depth);
        if (depth <= 0) {
            PopMatrix();
            return;
        }
        if (depth >= orderingTableBucketCount)
            depth = orderingTableBucketCount - 1;
        {
            u32 *ot = (u32 *)((depth << 2) + (u32)table);
            *(u32 *)packet = (*ot & 0xFFFFFF) | (9 << 24);
            *ot = (u32)packet & 0xFFFFFF;
        }
        packet += sizeof(GouraudTexturedTriangle);
        break;
    }
    case 0x2C: {
        *(TexturedQuad *)packet = debris->packet.flat;
        gte_avsz3();
        gte_stsxy3(&((TexturedQuad *)packet)->vertex[0].screen,
                   &((TexturedQuad *)packet)->vertex[1].screen,
                   &((TexturedQuad *)packet)->vertex[2].screen);
        gte_stotz(depth);
        gte_ldv0(&debris->corners[3]);
        gte_rtps();
        if (depth <= 0) {
            PopMatrix();
            return;
        }
        if (depth >= orderingTableBucketCount)
            depth = orderingTableBucketCount - 1;
        gte_stsxy(&((TexturedQuad *)packet)->vertex[3].screen);
        {
            u32 *ot = (u32 *)((depth << 2) + (u32)table);
            *(u32 *)packet = (*ot & 0xFFFFFF) | (9 << 24);
            *ot = (u32)packet & 0xFFFFFF;
        }
        packet += sizeof(TexturedQuad);
        break;
    }
    case 0x24: {
        *(TexturedTriangle *)packet = debris->packet.flatTriangle;
        gte_avsz3();
        gte_stsxy3(&((TexturedTriangle *)packet)->vertex[0].screen,
                   &((TexturedTriangle *)packet)->vertex[1].screen,
                   &((TexturedTriangle *)packet)->vertex[2].screen);
        gte_stotz(depth);
        if (depth <= 0) {
            PopMatrix();
            return;
        }
        if (depth >= orderingTableBucketCount)
            depth = orderingTableBucketCount - 1;
        {
            u32 *ot = (u32 *)((depth << 2) + (u32)table);
            *(u32 *)packet = (*ot & 0xFFFFFF) | (7 << 24);
            *ot = (u32)packet & 0xFFFFFF;
        }
        packet += sizeof(TexturedTriangle);
        break;
    }
    }

    *cursor = packet;
    PopMatrix();
}
