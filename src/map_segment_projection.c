#include "gte_square.h"
#include "map_collision.h"
#include "vector_projection.h"
#include "rounded_multiply.h"

static inline void interpolateSegment(const MapSegment *segment, s32 fraction, s32 *out) {
    u32 dx = (u32)segment->delta[0] * fraction;
    u32 dy = (u32)segment->delta[1] * fraction;
    u32 dz = (u32)segment->delta[2] * fraction;
    const s32 *start = segment->start;
    u32 x = (u32)start[0] << 12;
    u32 y = (u32)start[1] << 12;
    u32 z = (u32)start[2] << 12;

    out[0] = x + dx;
    out[1] = y + dy;
    out[2] = z + dz;
}

s32 projectSegmentOntoFace(const MapCollisionFace *face, const MapSegment *segment, s32 mode, s32 *out) {
    s32 fraction;
    GteVector endpoint;
    s16 axis[3];
    GteVector difference;
    u32 x, y, z;
    s32 scale;

    fraction = intersectSegmentWithFace(face, segment);
    if (fraction < 0)
        return -1;

    interpolateSegment(segment, fraction, out);

    /* Modes 1 and 2 displace the endpoint along the face normal. */
    if ((u32)mode >= 3)
        return fraction;
    if (mode) {
        s32 *end = endpoint.component;
        s32 *delta = difference.component;

        x = ((u32)segment->start[0] + segment->delta[0]) << 12;
        y = ((u32)segment->start[1] + segment->delta[1]) << 12;
        z = ((u32)segment->start[2] + segment->delta[2]) << 12;
        endpoint.component[0] = x;
        end[1] = y;
        end[2] = z;
        {
            s32 px = out[0], py = out[1], pz = out[2];
            s32 ex = end[0], ey = end[1], ez = end[2];
            px -= (u32)ex;
            py -= (u32)ey;
            pz -= (u32)ez;
            difference.component[0] = px;
            delta[1] = py;
            delta[2] = pz;
        }
        normalizeVec32To16(face->normal, axis);
        scale = dotVec32By16(delta, axis);
        if (mode == 2)
            scale = (u32)scale << 1;
        addScaledVec16To32(end, axis, (u32)scale + 0x1800, 12);
        {
            s32 px = end[0], py = end[1], pz = end[2];
            out[0] = px;
            out[1] = py;
            out[2] = pz;
        }
    }
    return fraction;
}
