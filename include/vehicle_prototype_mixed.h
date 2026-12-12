/* Shared body of three vehicle render leaves. The project does not call them.
 * Each prototype keeps its hardware frame, matrix selector and COP2 pipeline.
 * Budget arithmetic, face decoding, packet writes and ordering-table links
 * use the live registers shared with those blocks and the two cold tails. */
#include "common.h"
register u8 *faceAddress __asm__("$19");
register u8 *cursor __asm__("$16");
register u32 shade __asm__("$24");
register u32 color __asm__("$13");
register u32 first __asm__("$8");
register u32 second __asm__("$9");
register u32 third __asm__("$10");
register u32 packed __asm__("$11");
register u32 stride __asm__("$12");
register u32 *screen __asm__("$17");
register u8 *range __asm__("$18");
register u8 *faces __asm__("$22");
register u8 *verts __asm__("$23");
register u8 *parts __asm__("$21");
register s32 count __asm__("$15");
#include "model_parts.h"
#include "textured_quad.h"
#include "vehicle_render.h"
#define face ((const ModelFace *)faceAddress)
#define lod ((const PartModel *)packed)
#define car ((const RenderVehicle *)stride)
#define list ((const PartList *)third)
#define quad ((TexturedQuad *)cursor)
#define tri ((TexturedTriangle *)cursor)
#define ADD(d,x,y) __asm__ volatile("add %0,%1,%2" : "=r"(d) : "r"(x),"r"(y))
#define SUB(d,x,y) __asm__ volatile("sub %0,%1,%2" : "=r"(d) : "r"(x),"r"(y))

/* Both winding paths dereference the same two packed screen coordinates.
 * The third load fills a different delay slot on each path. */
#define READ_FIRST_TWO_SCREENS() do { \
    first = *(const u32 *)first; \
    second = *(const u32 *)second; \
} while (0)

void PROTOTYPE_FUNCTION(u8 *order, u32 *entry, u8 **output, u8 *limit, RenderVehicle *model, s32 level) {
    register u32 code __asm__("$2");
    __asm__ volatile(".set noat\n\t"
                     ".set noreorder\n\t"
                     "addiu $29,$29,-0x50\n\t"
                     "sw $31,0x2C($29)\n\t"
                     "sw $16,0x30($29)\n\t"
                     "sw $17,0x34($29)\n\t"
                     "sw $18,0x38($29)\n\t"
                     "sw $19,0x3C($29)\n\t"
                     "sw $20,0x40($29)\n\t"
                     "sw $21,0x44($29)\n\t"
                     "sw $22,0x48($29)\n\t"
                     "sw $23,0x4C($29)\n\t"
                     "lw $12,0x60($29)\n\t"
                     "lw $11,0x64($29)\n\t"
                     "lw $16,0x0($6)\n\t"
                     ".set reorder" : "=r"(stride), "=r"(packed), "=r"(cursor) : "r"(output) : "memory");
    /* LOD arrays are selected by a byte offset into the vehicle. */
    packed <<= 2;
    packed += stride;
    third = (u32)lod->lists[0];
    first = list->faceCount;
#if PROTOTYPE_BUDGET == 36
    second = first << 3;
#else
    second = first << 2;
#endif
    ADD(second, second, first);
#if PROTOTYPE_BUDGET == 76
    second <<= 2;
    SUB(second, second, first);
#endif
#if PROTOTYPE_BUDGET == 40
    first = second << 3;
#else
    first = second << 2;
#endif
    first += (u32)cursor;
#if PROTOTYPE_BUDGET != 40
    first += 12;
#endif
    first = (s32)first < (s32)limit;
    __asm__ volatile(".set noreorder\n\t"
                     "beqz $8,.Ldone\n\t"
                     "nop\n\t"
                     ".set reorder" : : "r"(first) : "memory");
    faces = (u8 *)lod->faces[0];
    verts = (u8 *)lod->vertices[0];
    parts = (u8 *)list->parts;
    shade = car->base.renderShade;
    /* The packed RGB value is discarded when part kind takes its register. */
    third = shade << 8;
    third |= shade;
    third <<= 8;
    third |= shade;
#if PROTOTYPE_BUDGET != 40
    __asm__ volatile("addi %0,%1,-127" : "=r"(first) : "r"(shade));
    second = (s32)first >> 31;
    first &= second;
    __asm__ volatile("addi %0,%1,127" : "=r"(shade) : "r"(first));
#endif
    __asm__ volatile(".set noreorder\n\t"
                     "lw $1,0x40($12)\n\t"
                     "nop\n\t"
                     "beqz $1,.Linit_parts\n\t"
                     "nop\n\t"
                     "lui $1,(0x02000000 >> 16)\n\t"
                     "or $10,$10,$1\n\t"
                     ".Linit_parts:\n\t"
                     "addu $3,$0,$0\n\t"
                     "lw $14,0x34($12)\n\t"
                     "nop\n\t"
                     "sll $14,$14,3\n\t"
                     "lb $25,0x0($4)\n\t"
                     "nop\n\t"
                     "blez $25,.Ldone\n\t"
                     "nop\n\t"
                     ".set reorder" : "+r"(third), "=r"(first) : "r"(parts), "r"(stride), "r"(order) : "memory");
    /* Select the unpadded scratchpad matrix. All nonnegative kinds fall through to 0x1f800096. */
    __asm__ volatile(".set noreorder\n\t"
                     ".Lpart_loop:\n\t"
                     "addiu $4,$4,1\n\t"
                     "lb $8,0x0($4)\n\t"
                     "nop\n\t"
                     "sll $18,$8,1\n\t"
                     "add $18,$18,$8\n\t"
                     "sll $18,$18,3\n\t"
                     "addu $18,$18,$21\n\t"
                     "lb $10,0x17($18)\n\t"
                     "lui $8,0x1F80\n\t"
                     "bltz $10,.Lmatrix_selected\n\t"
                     "addiu $2,$8,0x0078\n\t"
                     "addiu $9,$0,0\n\t"
                     "bne $10,$9,.Lcheck_kind1\n\t"
                     "addiu $2,$8,0x003C\n\t"
                     ".Lcheck_kind1:\n\t"
                     "addiu $9,$0,1\n\t"
                     "bne $10,$9,.Lcheck_kind2\n\t"
                     "addiu $2,$8,0x0000\n\t"
                     ".Lcheck_kind2:\n\t"
                     "addiu $9,$0,2\n\t"
                     "bne $10,$9,.Lcheck_kind3\n\t"
                     "addiu $2,$8,0x005A\n\t"
                     ".Lcheck_kind3:\n\t"
                     "addiu $9,$0,3\n\t"
                     "bne $10,$9,.Lkind_fallback\n\t"
                     "addiu $2,$8,0x001E\n\t"
                     ".Lkind_fallback:\n\t"
                     "addiu $2,$8,0x0096\n\t"
                     ".Lmatrix_selected:\n\t"
                     "beq $2,$3,.Lproject_part\n\t"
                     "addu $3,$2,$0\n\t"
                     "lw $8,0x0($2)\n\t"
                     "lw $9,0x4($2)\n\t"
                     "lw $10,0x8($2)\n\t"
                     "lw $11,0xC($2)\n\t"
                     "ctc2 $8,$0\n\t"
                     "ctc2 $9,$1\n\t"
                     "ctc2 $10,$2\n\t"
                     "ctc2 $11,$3\n\t"
                     "lw $8,0x10($2)\n\t"
                     "lw $9,0x12($2)\n\t"
                     "lw $10,0x16($2)\n\t"
                     "lw $11,0x1A($2)\n\t"
                     "ctc2 $8,$4\n\t"
                     "ctc2 $9,$5\n\t"
                     "ctc2 $10,$6\n\t"
                     "ctc2 $11,$7\n\t"
                     ".Lproject_part:\n\t"
                     "addiu $18,$18,0\n\t"
                     "addu $18,$18,$14\n\t"
                     ".set reorder" : "=r"(range), "=r"(packed), "=r"(first), "=r"(second), "=r"(third) : "r"(parts) : "memory");
    first = ((u32 *)range)[1];
    screen = (u32 *)0x1f800000;
    /* Project triples into the original unaligned screen cache at 0x1f8000d2. */
    __asm__ volatile(".set noreorder\n\t"
                     "andi $20,$8,0xFFFF\n\t"
                     "sll $20,$20,3\n\t"
                     "add $20,$20,$23\n\t"
                     "srl $15,$8,16\n\t"
                     "beqz $15,.Lnext_part\n\t"
                     "addiu $17,$17,0x00D2\n\t"
                     "addiu $8,$17,-0xC\n\t"
                     ".Lvertex_loop:\n\t"
                     "lwc2 $0,0x0($20)\n\t"
                     "lwc2 $1,0x4($20)\n\t"
                     "lwc2 $2,0x8($20)\n\t"
                     "lwc2 $3,0xC($20)\n\t"
                     "lwc2 $4,0x10($20)\n\t"
                     "lwc2 $5,0x14($20)\n\t"
                     "addiu $8,$8,0xC\n\t"
                     "addi $15,$15,-3\n\t"
                     "cop2 0x0280030\n\t"
                     "addiu $20,$20,0x18\n\t"
                     "swc2 $12,0x0($8)\n\t"
                     "swc2 $13,0x4($8)\n\t"
                     "swc2 $14,0x8($8)\n\t"
                     "bgtz $15,.Lvertex_loop\n\t"
                     "nop\n\t"
                     ".set reorder" : "+r"(screen), "=r"(count) : "r"(first), "r"(verts) : "memory");
    first = *(u32 *)range;
    second = (u16)first;
    faceAddress = (u8 *)(second << 2);
    ADD(faceAddress, faceAddress, second);
    faceAddress = (u8 *)((u32)faceAddress << 2);
    ADD(faceAddress, faceAddress, faces);
    count = first >> 16;
    __asm__ volatile(".set noreorder\n\t"
                     "blez $15,.Lnext_part\n\t"
                     "nop\n\t"
                     ".Lface_loop:\n\t"
                     ".set reorder" : : "r"(count), "r"(faceAddress) : "memory");
    color = *(const u32 *)face;
    packed = *(const u32 *)face->vertices;
    second = color >> 24;
    code = second & 0x7f;
    stride = second & 0x80;
    first = (u8)packed;
    first <<= 2;
    first += (u32)screen;
    packed >>= 8;
    second = (u8)packed;
    second <<= 2;
    second += (u32)screen;
    packed >>= 8;
    third = (u8)packed;
    third <<= 2;
    /* The double-sided path branches around NCLIP with the third address in its delay slot. */
    __asm__ volatile(".set noreorder\n\t"
                     "bnez $12,.Ldouble_sided\n\t"
                     "addu $10,$10,$17\n\t"
                     "lwc2 $12,0x0($8)\n\t"
                     "lwc2 $13,0x0($9)\n\t"
                     "lwc2 $14,0x0($10)\n\t"
                     ".set reorder" : "+r"(third) : "r"(stride), "r"(first), "r"(second), "r"(screen) : "memory");
    READ_FIRST_TWO_SCREENS();
    __asm__ volatile(".set noreorder\n\t"
                     "cop2 0x1400006\n\t"
                     "mfc2 $12,$24\n\t"
                     ".set reorder" : "=r"(stride) : : "memory");
    third = *(const u32 *)third;
    __asm__ volatile(".set noreorder\n\t"
                     "blez $12,.Lnext_face\n\t"
                     "addiu $2,$2,-0x24\n\t"
                     "beqz $2,.Lpoly_ft3\n\t"
                     ".Lpoly_ft4:\n\t"
                     "srl $11,$11,8\n\t"
                     ".set reorder" : "+r"(code), "+r"(packed) : "r"(stride) : "memory");
    packed <<= 2;
    packed += (u32)screen;
    packed = *(u32 *)packed;
    /* Textured quad with nine DMA words. */
    quad->vertex[0].screen = first;
    quad->vertex[1].screen = second;
    quad->vertex[2].screen = third;
    quad->vertex[3].screen = packed;
    first = face->uv0Clut;
    second = face->uv1Page;
    third = face->uv2;
    packed = face->uv3;
    quad->vertex[0].texture.word = first;
    quad->vertex[1].texture.word = second;
    quad->vertex[2].texture.halves.uv = third;
    quad->vertex[3].texture.halves.uv = packed;
    second = 0x7fffffff;
    first = color & second;
    first |= shade;
    quad->command.color = first;
    second = 9;
    quad->tag.length = second;
    stride = sizeof(TexturedQuad);
    __asm__ volatile(".Ladd_prim:" : "+r"(stride) : "r"(cursor), "r"(entry) : "memory");
    /* Keep the packet length byte and replace the low 24 bits with the old head. */
    third = *entry;
    packed = *(u32 *)cursor;
    first = 0xff000000;
    __asm__("not %0,%1" : "=r"(second) : "r"(first));
    third &= second;
    packed &= first;
    packed |= third;
    *(u32 *)cursor = packed;
    packed = (u32)cursor & second;
    *entry = packed;
    ADD(cursor, cursor, stride);
    /* Return after the last part. The triangle packet writer follows the return in memory. */
    __asm__ volatile(".set noreorder\n\t"
                     ".Lnext_face:\n\t"
                     "addi $15,$15,-1\n\t"
                     "bgtz $15,.Lface_loop\n\t"
                     "addiu $19,$19,0x14\n\t"
                     ".Lnext_part:\n\t"
                     "addi $25,$25,-1\n\t"
                     "bgtz $25,.Lpart_loop\n\t"
                     "nop\n\t"
                     ".Ldone:\n\t"
                     "sw $16,0x0($6)\n\t"
                     "lw $31,0x2C($29)\n\t"
                     "lw $16,0x30($29)\n\t"
                     "lw $17,0x34($29)\n\t"
                     "lw $18,0x38($29)\n\t"
                     "lw $19,0x3C($29)\n\t"
                     "lw $20,0x40($29)\n\t"
                     "lw $21,0x44($29)\n\t"
                     "lw $22,0x48($29)\n\t"
                     "lw $23,0x4C($29)\n\t"
                     "jr $31\n\t"
                     "addiu $29,$29,0x50\n\t"
                     ".Lpoly_ft3:\n\t"
                     ".set reorder" : "=r"(first), "=r"(second), "=r"(third) : "r"(cursor) : "memory");
    /* Textured triangle with seven DMA words. */
    tri->vertex[0].screen = first;
    tri->vertex[1].screen = second;
    tri->vertex[2].screen = third;
    first = face->uv0Clut;
    second = face->uv1Page;
    third = face->uv2;
    tri->vertex[0].texture.word = first;
    tri->vertex[1].texture.word = second;
    tri->vertex[2].texture.halves.uv = third;
    second = 0x7fffffff;
    first = color & second;
    first |= shade;
    tri->command.color = first;
    second = 7;
    tri->tag.length = second;
    /* The triangle path rejoins the ordering-table code with a 32-byte packet. */
    __asm__ volatile(".set noreorder\n\t"
                     "j .Ladd_prim\n\t"
                     "addiu $12,$0,0x20\n\t"
                     ".Ldouble_sided:\n\t"
                     ".set reorder" : "=r"(first), "=r"(second) : : "memory");
    READ_FIRST_TWO_SCREENS();
    __asm__ volatile(".set noreorder\n\t"
                     "addiu $2,$2,-0x24\n\t"
                     "bnez $2,.Lpoly_ft4\n\t"
                     "lw $10,0x0($10)\n\t"
                     "j .Lpoly_ft3\n\t"
                     "nop\n\t"
                     ".set reorder\n\t"
                     ".set at\n\t"
                     ".if 0" : : : "memory");
}
__asm__(".endif");
