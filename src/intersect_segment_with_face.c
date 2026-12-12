#include "map_collision.h"
#include "gte_macros.h"

#define MULT(x, y) __asm__ volatile("mult %0,%1" : : "r"(x), "r"(y) : "hi", "lo")
#define READ(low, high) __asm__ volatile("mflo %0\n\tmfhi %1" : "=r"(low), "=r"(high))
#define SUB(out, x, y) __asm__ volatile("sub %0,%1,%2" : "=r"(out) : "r"(x), "r"(y))
#define ADD(out, x, y) __asm__ volatile("add %0,%1,%2" : "=r"(out) : "r"(x), "r"(y))

s32 intersectSegmentWithFace(const MapCollisionFace *face, const MapSegment *segment) {
    register u32 dx __asm__("$8");
    register u32 dy __asm__("$9");
    register u32 dz __asm__("$10");
    register u32 nx __asm__("$11");
    register u32 ny __asm__("$12");
    register u32 nz __asm__("$13");
    register u32 sx __asm__("$14");
    register u32 sy __asm__("$15");
    register u32 sz __asm__("$24");
    register u32 denLow __asm__("$6");
    register u32 denHigh __asm__("$7");
    register u32 numLow __asm__("$5");
    register u32 numHigh __asm__("$25");
    register u32 low __asm__("$2");
    register u32 high __asm__("$3");
    register u32 remaining __asm__("$1");
    register u32 fracLow __asm__("$4");
    __asm__ volatile(".set noat");
    dx = segment->delta[0];
    dy = segment->delta[1];
    dz = segment->delta[2];
    nx = face->normal[0];
    ny = face->normal[1];
    nz = face->normal[2];

    /* Signed dot(delta, normal), accumulating low-word carry into denHigh. */
    MULT(dx, nx);
    READ(denLow, denHigh);
    MULT(dy, ny);
    READ(low, high);
    denLow += low;
    low = denLow < low;
    MULT(dz, nz);
    denHigh += low;
    denHigh += high;
    READ(low, high);
    denLow += low;
    low = denLow < low;
    denHigh += low;
    denHigh += high;
    /* A back face still reads vertex X in the branch delay slot. */
    __asm__ volatile(".set noreorder\n\tbgez %1,.LfaceMiss\n\tlh %0,12(%2)\n\t.set reorder"
                     : "=r"(low) : "r"(denHigh), "r"(face) : "memory");
    high = face->vertices[0].y;
    remaining = face->vertices[0].z;
    sx = segment->start[0];
    sy = segment->start[1];
    sz = segment->start[2];
    SUB(low, low, sx);
    SUB(high, high, sy);
    SUB(remaining, remaining, sz);

    /* Signed dot(vertex - start, normal). */
    MULT(low, nx);
    READ(numLow, numHigh);
    MULT(high, ny);
    READ(low, high);
    numLow += low;
    low = numLow < low;
    MULT(remaining, nz);
    numHigh += low;
    numHigh += high;
    READ(low, high);
    numLow += low;
    low = numLow < low;
    numHigh += low;
    numHigh += high;
    /* Accept denominator <= numerator <= 0. The endpoint X add traps
     * even on the rejecting high-word comparison. */
    __asm__ volatile(".set noreorder\n\tbgtz %1,.LfaceMiss\n\tnop"
                     "\n\tbltz %1,.LcheckDenominator\n\tslt $1,%1,%2"
                     "\n\tbnez %3,.LfaceMiss\n\tnop"
                     "\n.LcheckDenominator:\n\tbnez $1,.LfaceMiss\n\tadd %0,%5,%0"
                     "\n\tbne %1,%2,.LplaneCrossed\n\tsltu $1,%3,%4"
                     "\n\tbnez $1,.LfaceMiss\n\tnop\n.LplaneCrossed:\n\t.set reorder"
                     : "+r"(dx) : "r"(numHigh), "r"(denHigh), "r"(numLow), "r"(denLow), "r"(sx) : "$1");
    ADD(dy, sy, dy);
    ADD(dz, sz, dz);
    remaining = face->vertices[0].attribute.vertexCount;

    /* Each cross product tests one polygon edge. Zero includes the boundary. */
    do {
        nx = face->vertices[0].x;
        ny = face->vertices[0].y;
        nz = face->vertices[0].z;
        SUB(low, dx, nx);
        SUB(high, dy, ny);
        gte_ldR11R12(low);
        gte_ldR22R23(high);
        SUB(low, dz, nz);
        gte_ldR33(low);
        SUB(nx, sx, nx);
        SUB(ny, sy, ny);
        SUB(nz, sz, nz);
        gte_ldir1(nx);
        gte_ldir2(ny);
        gte_ldir3(nz);
        __asm__ volatile("nop\n\tnop");
        gte_op0();
        nx = face->edges[0].x;
        low = face->edges[0].y;
        nz = face->edges[0].z;
        gte_stmac1(ny);
        gte_stmac2(high);
        MULT(ny, nx);
        READ(nx, ny);
        MULT(high, low);
        READ(low, high);
        nx += low;
        low = nx < low;
        ny += low;
        ny += high;
        gte_stmac3(low);
        MULT(low, nz);
        READ(low, high);
        nx += low;
        low = nx < low;
        ny += low;
        ny += high;
        __asm__ volatile(".set noreorder\n\tbltz %1,.LfaceMiss\n\taddi %0,%0,-1\n\t.set reorder"
                         : "+r"(remaining) : "r"(ny));
        face = (const MapCollisionFace *)((const u8 *)face + sizeof(MapCollisionVector));
    } while ((s32)remaining > 0);

    /* Transfer the Q12 numerator and denominator straight to signed division. */
    fracLow = numLow << 12;
    low = numLow >> 20;
    numLow = numHigh << 12;
    __asm__ volatile(".set noreorder\n\tj func_800624AC\n\tor %0,%0,%1\n\t.set reorder" : "+r"(numLow) : "r"(low), "r"(fracLow), "r"(denLow), "r"(denHigh));
    __asm__ volatile(".LfaceMiss:\n\t.set at");
    return -1;
}
