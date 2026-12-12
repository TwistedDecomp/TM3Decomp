#ifndef TM3_TERRAIN_RENDER_PIPELINE_H
#define TM3_TERRAIN_RENDER_PIPELINE_H

#include "common.h"
/* These registers cross the tile loop, packet emitters and the cold blocks
 * after the return. The same register holds a vertex index, its byte offset
 * and then its projected depth or color as the packet advances. */
register u32 address __asm__("$1");
register u32 sample __asm__("$2");
register u32 table __asm__("$4");
register u32 cursor __asm__("$5");
register u32 lastBucket __asm__("$6");
register u32 bucket __asm__("$7");
register u32 first __asm__("$8");
register u32 second __asm__("$9");
register u32 third __asm__("$10");
register u32 fourth __asm__("$11");
register u32 screens __asm__("$13");
register u32 depths __asm__("$14");
register u32 outside __asm__("$15");
register u32 pass __asm__("$16");
register u32 textureOffset __asm__("$18");
register s32 centerX __asm__("$19");
register s32 centerZ __asm__("$20");
register u32 order __asm__("$21");
register u32 remaining __asm__("$22");
register u32 limit __asm__("$23");
register u32 record __asm__("$24");
register u32 facesLeft __asm__("$25");
register u32 area __asm__("$3");

#include "map_tile_draw.h"
#include "gte_macros.h"
#include "terrain_faces.h"
#include "terrain_visibility.h"

#define GOURAUD_DEPTH_BIAS (((const GouraudMapQuad *)record)->shading.flags.depthBias)
#define FLAT_DEPTH_BIAS (((const FlatMapQuad *)record)->depthBias)
#define ADD(d,a,b) __asm__ volatile("add %0,%1,%2" : "=r"(d) : "r"(a),"r"(b))
#define SUB(d,a,b) __asm__ volatile("sub %0,%1,%2" : "=r"(d) : "r"(a),"r"(b))
#define ADDI(d,a,b) __asm__ volatile("addi %0,%1," #b : "=r"(d) : "r"(a))

/* The caller saved the live table and bucket limit on the stack.
 * Reuse their registers for the first and third subdivision arguments.
 * The call delay slot supplies the vertex list in the second argument. */
#define PREPARE_SUBDIVISION() do { \
    bucket <<= 2; \
    ADD(bucket, bucket, table); \
    lastBucket = cursor; \
    table = record; \
} while (0)

#define MARK_OUTSIDE_X() do { \
    address = ((const u16 *)screens)[0]; \
    bucket = ((const u16 *)screens)[2]; \
    record = ((const u16 *)screens)[4]; \
    address = fourth < address; \
    bucket = fourth < bucket; \
    record = fourth < record; \
    ((u8 *)outside)[0] = address; \
    ((u8 *)outside)[1] = bucket; \
    ((u8 *)outside)[2] = record; \
} while (0)

#define READ_INDICES_3() do { \
    first = (s8)((const MapPolygon *)record)->vertex[0]; \
    second = (s8)((const MapPolygon *)record)->vertex[1]; \
    third = (s8)((const MapPolygon *)record)->vertex[2]; \
} while (0)

#define SCALE_INDICES_3() do { \
    first <<= 2; \
    second <<= 2; \
    third <<= 2; \
} while (0)

#define READ_INDICES_4() do { \
    READ_INDICES_3(); \
    fourth = (s8)((const MapPolygon *)record)->vertex[3]; \
} while (0)

#define SCALE_INDICES_4() do { \
    SCALE_INDICES_3(); \
    fourth <<= 2; \
} while (0)

/* SXY stores occur between the texture-word and final UV writes. */
#define WRITE_TEXTURE_PAIR(Packet) do { \
    address = ((const QuadTexture *)sample)->uv0Clut; \
    bucket = ((const QuadTexture *)sample)->uv1Page; \
    ((Packet *)cursor)->vertex[0].texture.word = address; \
    ((Packet *)cursor)->vertex[1].texture.word = bucket; \
} while (0)

#define WRITE_QUAD_UVS(Packet) do { \
    address = (s16)((const QuadTexture *)sample)->uv2; \
    bucket = (s16)((const QuadTexture *)sample)->uv3; \
    ((Packet *)cursor)->vertex[2].texture.halves.uv = address; \
    ((Packet *)cursor)->vertex[3].texture.halves.uv = bucket; \
} while (0)

#define WRITE_TRIANGLE_UV(Packet) do { \
    address = (s16)((const QuadTexture *)sample)->uv2; \
    ((Packet *)cursor)->vertex[2].texture.halves.uv = address; \
} while (0)

/* Triangles count their first vertex twice. The quad averages all four.
 * Both paths use trapping additions and convert the result to an OT bucket. */
#define ACCUMULATE_DEPTH_3() do { \
    address = depths + first; \
    first = *(const s32 *)address; \
    address = depths + second; \
    sample = *(const s32 *)address; \
    address = depths + third; \
    ADD(first, first, first); \
    ADD(first, first, sample); \
    sample = *(const s32 *)address; \
    ADD(first, first, sample); \
    first = (s32)first >> 4; \
} while (0)

#define ACCUMULATE_DEPTH_4() do { \
    address = depths + first; \
    first = *(const s32 *)address; \
    address = depths + second; \
    sample = *(const s32 *)address; \
    address = depths + third; \
    ADD(first, first, sample); \
    sample = *(const s32 *)address; \
    address = depths + fourth; \
    ADD(first, first, sample); \
    sample = *(const s32 *)address; \
    ADD(first, first, sample); \
    first = (s32)first >> 4; \
} while (0)

#define CLAMP_BUCKET(bias) do { \
    address = (bias); \
    ADD(bucket, first, address); \
    SUB(address, bucket, lastBucket); \
    sample = (s32)address >> 31; \
    address &= sample; \
    ADD(bucket, address, lastBucket); \
} while (0)

/* Subdivision changes the cursor. Each face consumes up to 64 buffer bytes. */
#define CLAMP_PACKET_ROOM() do { \
    first = limit - cursor; \
    first = (s32)first >> 6; \
    SUB(second, first, facesLeft); \
    third = (s32)second >> 31; \
    second &= third; \
    ADD(facesLeft, second, facesLeft); \
} while (0)

#define WRITE_GOURAUD_3(Packet) do { \
    first = *(const u32 *)record; \
    second = ((const GouraudMapQuad *)record)->shading.otherColors[0]; \
    third = ((const GouraudMapQuad *)record)->shading.otherColors[1]; \
    ((Packet *)cursor)->vertex[0].command.word = first; \
    ((Packet *)cursor)->vertex[1].command.word = second; \
    ((Packet *)cursor)->vertex[2].command.word = third; \
} while (0)

#define WRITE_GOURAUD_4(Packet) do { \
    first = *(const u32 *)record; \
    second = ((const GouraudMapQuad *)record)->shading.otherColors[0]; \
    third = ((const GouraudMapQuad *)record)->shading.otherColors[1]; \
    fourth = ((const GouraudMapQuad *)record)->shading.otherColors[2]; \
    ((Packet *)cursor)->vertex[0].command.word = first; \
    ((Packet *)cursor)->vertex[1].command.word = second; \
    ((Packet *)cursor)->vertex[2].command.word = third; \
    ((Packet *)cursor)->vertex[3].command.word = fourth; \
} while (0)

#define WRITE_FLAT_COLOR(Packet) do { \
    first = *(const u32 *)record; \
    ((Packet *)cursor)->command.color = first; \
} while (0)

#define LOAD_SCREEN_TRIPLE() do { \
    address = screens + first; \
    __asm__ volatile("lwc2 $12,0(%0)" : : "r"(address) : "memory"); \
    address = screens + second; \
    __asm__ volatile("lwc2 $13,0(%0)" : : "r"(address) : "memory"); \
    address = screens + third; \
    __asm__ volatile("lwc2 $14,0(%0)" : : "r"(address) : "memory"); \
} while (0)

#endif
