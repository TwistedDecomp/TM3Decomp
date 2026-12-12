/*
 * intersectSegmentWithFace (0x800138A0, 496 B) — directed 3D segment vs convex
 * front-facing MapCollisionFace intersection test. Sole caller in SCUS_942.49:
 * projectSegmentOntoFace (0x8001453C, src/map_segment_projection.c:28).
 *
 * Hit / rejection rules (verified directly against retail SCUS_942.49):
 *   - denominator = dot64(segment->delta, face->normal):
 *       >= 0 -> return -1 (rejects back-face approach, parallel, and zero-length).
 *   - numerator = dot64(face->vertices[0] - segment->start, face->normal):
 *       numerator > 0 || numerator < denominator -> return -1.
 *       Accepts exact segment endpoints: start on plane (numerator == 0 -> t = 0)
 *       and end on plane (numerator == denominator -> t = 4096).
 *   - Edge loop (count = face->vertices[0].attribute.vertexCount, do-while >= 1 iteration):
 *       Loads end - v[i] into GTE R11/R22/R33 (16-bit signed truncation, leaves
 *       c2r0/c2r2/c2r4 modified) and start - v[i] into GTE IR1/IR2/IR3, runs
 *       inline GTE `op 0` (gte_op0()), and rejects (-1) iff dot64(MAC, edge[i]) < 0.
 *       Accepts exact polygon edges and vertices (side == 0).
 *   - On hit: tail-calls func_800624AC (__divdi3) with ((numerator << 12), denominator),
 *     returning truncated Q12 fraction in [0..4096] (e.g. 1/3 -> 1365, 1/2 -> 2048).
 *
 * Stock PsyQ 4.4 (-O2 -G8 | ASPSX 2.77): 676 / 496 B (+180 B), 169 differing
 * words (improved from 820 B / 205w by replacing func_8005C008 + stack arrays
 * with inline gte_op0(), also fixing GTE c2r0/c2r2/c2r4 side-effect fidelity;
 * 604 B / 151w under PsyQ 4.6). First unresolved instruction +0x00 (retail
 * `lw $t0, 0xC($a1)` vs compiled `addiu $sp, $sp, -64`): retail is frameless,
 * tail-calls `j func_800624AC`, uses explicit `$at`, 13 trapping `sub`/`add`/
 * `addi` insns, and reversed `mflo; mfhi`.
 */
#include "map_collision.h"
#include "vector_length.h"
#include "gte_macros.h"

extern s64 func_800624AC(s64 numerator, s64 denominator);

s32 func_800138A0(const MapCollisionFace *face, const MapSegment *segment) {
    const MapCollisionVector *vertex = face->vertices;
    const MapCollisionVector *edge = face->edges;
    s32 dx = segment->delta[0], dy = segment->delta[1], dz = segment->delta[2];
    s32 nx = face->normal[0], ny = face->normal[1], nz = face->normal[2];
    s64 denominator = (s64)(vectorProduct(dx, nx) + vectorProduct(dy, ny) + vectorProduct(dz, nz));
    s32 sx, sy, sz, ex, ey, ez;
    s64 numerator;
    s32 remaining;

    if (denominator >= 0)
        return -1;

    sx = segment->start[0];
    sy = segment->start[1];
    sz = segment->start[2];
    numerator = (s64)(vectorProduct(vertex->x - sx, nx)
                    + vectorProduct(vertex->y - sy, ny)
                    + vectorProduct(vertex->z - sz, nz));
    if (numerator > 0 || numerator < denominator)
        return -1;

    ex = sx + dx;
    ey = sy + dy;
    ez = sz + dz;
    remaining = vertex->attribute.vertexCount;
    do {
        s32 vx = vertex->x, vy = vertex->y, vz = vertex->z;
        s32 cx, cy, cz;

        gte_ldR11R12(ex - vx);
        gte_ldR22R23(ey - vy);
        gte_ldR33(ez - vz);
        gte_ldir1(sx - vx);
        gte_ldir2(sy - vy);
        gte_ldir3(sz - vz);
        gte_op0();
        gte_stmac1(cx);
        gte_stmac2(cy);
        gte_stmac3(cz);

        if ((s64)(vectorProduct(cx, edge->x) + vectorProduct(cy, edge->y) + vectorProduct(cz, edge->z)) < 0)
            return -1;
        vertex++;
        edge++;
    } while (--remaining > 0);

    return (s32)func_800624AC((s64)((u64)numerator << 12), denominator);
}
