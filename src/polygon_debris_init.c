#include "polygon_debris.h"
#include "pivot_rotation.h"
#include "debris_motion.h"
#include "gte_sqrt.h"
#include "effect_matrix.h"
#include "terrain_faces.h"

#define COPY_DEBRIS_UV(dst, src) do { \
    (dst).u = (src).u; \
    (dst).v = (src).v; \
} while (0)

#define COPY_DEBRIS_RGB(dst, src) do { \
    (dst)[0] = (src)[0]; \
    (dst)[1] = (src)[1]; \
    (dst)[2] = (src)[2]; \
} while (0)

static inline void setFlatDebrisPacket(PolygonDebris *debris, const FlatMapQuad *face,
                                       s32 count, u8 code) {
    debris->packet.flat.tag.length = 1 + count * 2;
    debris->packet.flat.command.bytes.code = code;
    debris->packet.flat.vertex[0].texture.halves.page = face->texture->corners.clut;
    debris->packet.flat.vertex[1].texture.halves.page = face->texture->corners.page;
    COPY_DEBRIS_UV(debris->packet.flat.vertex[0].texture.bytes, face->texture->corners.first);
    COPY_DEBRIS_UV(debris->packet.flat.vertex[1].texture.bytes, face->texture->corners.second);
    COPY_DEBRIS_UV(debris->packet.flat.vertex[2].texture.bytes, face->texture->corners.third);
    if (count == 4) {
        COPY_DEBRIS_UV(debris->packet.flat.vertex[3].texture.bytes, face->texture->corners.fourth);
    }
    debris->packet.flat.command.bytes.red = face->polygon.color[0];
    debris->packet.flat.command.bytes.green = face->polygon.color[1];
    debris->packet.flat.command.bytes.blue = face->polygon.color[2];
}

static inline void setShadedDebrisPacket(PolygonDebris *debris, const GouraudMapQuad *face,
                                         s32 count, u8 code) {
    debris->packet.shaded.tag.length = count * 3;
    debris->packet.shaded.vertex[0].command.bytes.code = code;
    debris->packet.shaded.vertex[0].texture.halves.page = face->texture->corners.clut;
    debris->packet.shaded.vertex[1].texture.halves.page = face->texture->corners.page;
    COPY_DEBRIS_UV(debris->packet.shaded.vertex[0].texture.bytes, face->texture->corners.first);
    COPY_DEBRIS_UV(debris->packet.shaded.vertex[1].texture.bytes, face->texture->corners.second);
    COPY_DEBRIS_UV(debris->packet.shaded.vertex[2].texture.bytes, face->texture->corners.third);
    if (count == 4) {
        COPY_DEBRIS_UV(debris->packet.shaded.vertex[3].texture.bytes, face->texture->corners.fourth);
    }
    COPY_DEBRIS_RGB(debris->packet.shaded.vertex[0].command.rgb, face->polygon.color);
    COPY_DEBRIS_RGB(debris->packet.shaded.vertex[1].command.rgb, face->shading.flags.rgb1);
    COPY_DEBRIS_RGB(debris->packet.shaded.vertex[2].command.rgb, face->shading.flags.rgb2);
    if (count == 4)
        COPY_DEBRIS_RGB(debris->packet.shaded.vertex[3].command.rgb, face->shading.flags.rgb3);
}

static inline void setDebrisPacket(PolygonDebris *debris, const MapPolygon *face) {
    switch (face->code) {
    case 0x3C:
        setShadedDebrisPacket(debris, (const GouraudMapQuad *)face, 4, 0x3C);
        break;
    case 0x34:
        setShadedDebrisPacket(debris, (const GouraudMapQuad *)face, 3, 0x34);
        break;
    case 0x2C:
        setFlatDebrisPacket(debris, (const FlatMapQuad *)face, 4, 0x2C);
        break;
    case 0x24:
        setFlatDebrisPacket(debris, (const FlatMapQuad *)face, 3, 0x24);
        break;
    }
}

/* Entity initializers receive the remaining spawner arguments in word slots. */
#define NEXT_POINTER(args, type) (((type *)((args) += sizeof(type)))[-1])

s32 initPolygonDebris(PolygonDebris *debris, char *args) {
    TransformAxis axis;
    const MapPolygon *face = NEXT_POINTER(args, const MapPolygon *);
    const MapVertex *vertices = NEXT_POINTER(args, const MapVertex *);
    const TransformVector *position = NEXT_POINTER(args, const TransformVector *);
    const GteVector *velocity = NEXT_POINTER(args, const GteVector *);
    s32 indices[4], count, i;
    TransformVector centroid;
    TransformVector *center;

    initializeDebrisMotion(&debris->motion, position->x, position->y, position->z, velocity);
    setIdentityRotationMatrix(&debris->motion.transform);
    debris->motion.transform.t[0] = debris->motion.position.x;
    debris->motion.transform.t[1] = debris->motion.position.y;
    debris->motion.transform.t[2] = debris->motion.position.z;
    randomDebrisAxis(&axis);
    buildAxisAngleRotation(&axis.x, nextGameRandom() % 409, &debris->motion.spin);
    debris->motion.collisionTicks = nextGameRandom() % 4 + 1;
    getMapPolygonCentroid(face, vertices, &centroid);
    count = getMapPolygonVertexIndices(face, indices, indices + 1, indices + 2, indices + 3);
    debris->radius = 0;
    for (i = 0; i < count; i++) {
        const MapVertex *v = &vertices[indices[i]];
        MapVertex *c = &debris->corners[i];
        s32 length;
        s32 x = v->x;
        s32 y = v->y;
        s32 z = v->z;
        center = &centroid;
        x = (u32)x - centroid.x;
        y = (u32)y - center->y;
        z = (u32)z - center->z;
        c->x = x;
        c->y = y;
        c->z = z;
        length = SquareRoot0((&debris->corners[i])->x * (&debris->corners[i])->x +
                             (&debris->corners[i])->y * (&debris->corners[i])->y +
                             (&debris->corners[i])->z * (&debris->corners[i])->z);
        if (length > debris->radius)
            debris->radius = length;
    }
    setDebrisPacket(debris, face);
    return 1;
}
