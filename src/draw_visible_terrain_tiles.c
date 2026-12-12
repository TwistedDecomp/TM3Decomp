#include "terrain_render_pipeline.h"

enum {
    EMPTY_TILE_INDEX = 0xffff,
    REPEAT_MIDDLE_PASS = 2,
    LAST_TERRAIN_PASS = 3,
    SUBDIVISION_DEPTH_LIMIT = 320
};

/* $ra holds the face stride between calls. The renderer saves the return
 * address in its 0x94-byte frame and has three packet paths after its return. */
s32 drawVisibleTerrainTiles(u32 *orderingTable, u8 *packetCursor, s32 buckets, u8 *packetLimit, s32 budget, PlayerView *view) {
    __asm__ volatile(".set noreorder\n\t"
                     ".set noat\n\t"
                     "addi $6,$6,-1\n\t"
                     "addiu $29,$29,-0x94\n\t"
                     "sw $31,0x40($29)\n\t"
                     "sw $16,0x44($29)\n\t"
                     "sw $17,0x48($29)\n\t"
                     "sw $18,0x4C($29)\n\t"
                     "sw $19,0x50($29)\n\t"
                     "sw $20,0x54($29)\n\t"
                     "sw $21,0x58($29)\n\t"
                     "sw $22,0x5C($29)\n\t"
                     "sw $23,0x60($29)\n\t"
                     "sw $4,0x64($29)\n\t"
                     "sw $5,0x68($29)\n\t"
                     "sw $6,0x6C($29)\n\t"
                     "sw $7,0x70($29)\n\t"
                     "addu $23,$7,$0\n\t"
                     "lw $7,0xA8($29)\n\t"
                     "lw $22,0xA4($29)\n\t"
                     ".set reorder"
                     : : : "memory", "$6", "$7", "$22", "$23");
    /* Normalize the horizontal camera forward vector in the scratchpad. */
    first = ((PlayerView *)bucket)->view.m[6];
    second = ((PlayerView *)bucket)->view.m[8];
    table = 0x1f800000;
    ((MapVertex *)table)->y = 0;
    first = 0u - first;
    ((MapVertex *)table)->x = first;
    ((MapVertex *)table)->z = second;
    __asm__ volatile(".set noreorder\n\t"
                     "jal gteNormalizeVec16To16\n\t"
                     "addu $5,$4,$0\n\t"
                     "lw $4,0x64($29)\n\t"
                     "lw $5,0x68($29)\n\t"
                     "lw $6,0x6C($29)\n\t"
                     "lw $7,0xA8($29)\n\t"
                     "lui $8,0x1F80\n\t"
                     "lh $8,0x4($8)\n\t"
                     "nop\n\t"
                     "addi $8,$8,8\n\t"
                     "sra $8,$8,4\n\t"
                     "addi $9,$8,-0x100\n\t"
                     "blez $9,.Lclamp_z_low\n\t"
                     "addi $9,$8,0x100\n\t"
                     "j .Llookup_acos\n\t"
                     "addiu $8,$0,0x100\n\t"
                     ".Lclamp_z_low:\n\t"
                     "bgez $9,.Llookup_acos\n\t"
                     "nop\n\t"
                     "addiu $8,$0,-0x100\n\t"
                     ".Llookup_acos:\n\t"
                     "lui $9,%%hi(terrainYawAngles)\n\t"
                     "addiu $9,$9,%%lo(terrainYawAngles)\n\t"
                     ".set reorder" : : : "memory", "$4", "$5", "$6", "$7", "$8", "$9");
    /* The signed yaw lookup covers normalized Z values from -256 to 256.
     * The sign of X selects which half of the circle to use. */
    ADDI(first, first, 0x100);
    first += second;
    fourth = *(const s8 *)first;
    first = 0x1f800000;
    first = ((const MapVertex *)first)->x;
    __asm__ volatile(".set noreorder\n\t"
                     "nop\n\t"
                     "bgez $8,.Lselect_sector\n\t"
                     "addiu $9,$0,0x100\n\t"
                     "subu $11,$9,$11\n\t"
                     ".Lselect_sector:\n\t"
                     ".set reorder"
                     : "+r"(fourth) : : "memory", "$8", "$9");
    /* Round the camera yaw to one of 64 tables, each 1,288 bytes. */
    fourth += 2;
    fourth >>= 2;
    fourth &= 63;
    __asm__("la %0,terrainTileVisitOrders" : "=r"(second));
    first = fourth << 2;
    first += fourth;
    first <<= 5;
    first += fourth;
    order = first << 3;
    order += second;
    first = ((const TileVisitOrder *)order)->count[0];
    second = ((const TileVisitOrder *)order)->count[1];
    __asm__ volatile(".set noreorder\n\t"
                     "lh $10,0x502($21)\n\t"
                     "lh $11,0x504($21)\n\t"
                     "sh $8,0x7C($29)\n\t"
                     "sh $9,0x7E($29)\n\t"
                     "sh $10,0x80($29)\n\t"
                     "sh $11,0x82($29)\n\t"
                     "sw $21,0x84($29)\n\t"
                     "sll $10,$8,1\n\t"
                     "addu $10,$10,$21\n\t"
                     "sw $10,0x88($29)\n\t"
                     "sw $10,0x8C($29)\n\t"
                     "sll $11,$9,1\n\t"
                     "addu $10,$10,$11\n\t"
                     "sw $10,0x90($29)\n\t"
                     ".set reorder"
                     : : : "memory", "$8", "$9", "$10", "$11");
    /* World coordinates become indices into the 64 by 64 tile grid. */
    centerX = ((PlayerView *)bucket)->position.x;
    centerZ = ((PlayerView *)bucket)->position.z;
    centerX >>= 10;
    centerX += 32;
    centerZ >>= 10;
    centerZ += 32;
    address = (u32)&((PlayerView *)bucket)->view;
    __asm__ volatile(".set noreorder\n\t"
                     "sw $1,0x10($29)\n\t"
                     "addu $16,$0,$0\n\t"
                     ".Lpass_loop:\n\t"
                     "sll $8,$16,2\n\t"
                     "addu $8,$8,$29\n\t"
                     "lw $21,0x84($8)\n\t"
                     "sll $8,$16,1\n\t"
                     "addu $8,$8,$29\n\t"
                     "lh $17,0x7C($8)\n\t"
                     ".Ltile_loop:\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$8", "$16", "$21");
    /* Four passes visit the near ring, the middle ring twice and the far ring. */
    first = ((const TileOffset *)order)->xAndTexture;
    second = ((const TileOffset *)order)->z;
    third = first & 1;
    textureOffset = third << 2;
    third <<= 3;
    ADD(textureOffset, textureOffset, third);
    first = (s32)first >> 1;
    ADD(first, first, centerX);
    ADD(second, second, centerZ);

    /* Reject coordinates outside the 64 by 64 grid. The branch delay slots
     * leave the column and row offsets in bytes in first and second. */
    __asm__ volatile(".set noreorder\n\t"
                     "lui $11,%%hi(activeTileMap)\n\t"
                     "addiu $11,$11,%%lo(activeTileMap)\n\t"
                     "lw $11,0x0($11)\n\t"
                     "bltz $8,.Lnext_tile\n\t"
                     "addiu $10,$8,-0x40\n\t"
                     "bgez $10,.Lnext_tile\n\t"
                     "addiu $10,$9,-0x40\n\t"
                     "bltz $9,.Lnext_tile\n\t"
                     "sll $8,$8,1\n\t"
                     "bgez $10,.Lnext_tile\n\t"
                     "sll $9,$9,7\n\t"
                     ".set reorder" : : : "memory", "$8", "$9", "$10", "$11");
    first += second;
    first += fourth;
    first = *(const u16 *)first;
    third = REPEAT_MIDDLE_PASS;
    second = EMPTY_TILE_INDEX;
    __asm__ volatile(".set noreorder\n\t"
                     "beq $8,$9,.Lnext_tile\n\t"
                     "sll $9,$8,3\n\t"
                     ".set reorder" : "=r"(second) : "r"(first), "r"(second) : "memory");
    /* The delay slot gives 8 * index. Each MapTile occupies (8 - 1) * 8 bytes. */
    SUB(second, second, first);
    second <<= 3;
    second += fourth;
    second += sizeof(TileMap);

    /* Both middle passes visit this tile. Draw its entities only on the first
     * visit, preserving the cursor and the tile across each draw callback. */
    __asm__ volatile(".set noreorder\n\t"
                     "beq $10,$16,.Ldraw_group\n\t"
                     "lw $8,0xC($9)\n\t"
                     "nop\n\t"
                     "beqz $8,.Ldraw_group\n\t"
                     "sw $5,0x14($29)\n\t"
                     "sw $9,0x1C($29)\n\t"
                     "sw $4,0x20($29)\n\t"
                     "sw $6,0x24($29)\n\t"
                     ".Lentity_loop:\n\t"
                     "sw $8,0x18($29)\n\t"
                     "lw $9,0x2C($8)\n\t"
                     "nop\n\t"
                     "addiu $4,$8,0x30\n\t"
                     "lw $5,0x20($29)\n\t"
                     "addiu $6,$29,0x14\n\t"
                     "jalr $9\n\t"
                     "addu $7,$23,$0\n\t"
                     "lw $8,0x18($29)\n\t"
                     "nop\n\t"
                     "lw $8,0xC($8)\n\t"
                     "nop\n\t"
                     "bnez $8,.Lentity_loop\n\t"
                     "nop\n\t"
                     "lw $5,0x14($29)\n\t"
                     "lw $9,0x1C($29)\n\t"
                     "lw $4,0x20($29)\n\t"
                     "lw $6,0x24($29)\n\t"
                     ".Ldraw_group:\n\t"
                     ".set reorder"
                     : : : "memory", "$4", "$5", "$6", "$7", "$8", "$9", "$10", "$11");

    /* Passes 0 and 1 use packet group zero. Passes 2 and 3 use group one. */
    third = pass >> 1;
    third <<= 3;
    first = second + third;
    facesLeft = ((const MapTile *)first)->groups[0].packetCount;
    __asm__ volatile(".set noreorder\n\t"
                     "nop\n\t"
                     "beqz $25,.Lnext_tile\n\t"
                     "nop\n\t"
                     ".set reorder"
                     : : : "memory");
    SUB(third, remaining, facesLeft);
    fourth = (s32)third >> 31;
    third &= fourth;
    ADD(facesLeft, third, facesLeft);
    second = limit - cursor;
    second = (s32)second >> 6;
    SUB(third, second, facesLeft);
    fourth = (s32)third >> 31;
    third &= fourth;
    ADD(facesLeft, third, facesLeft);
    __asm__ volatile(".set noreorder\n\t"
                     "beqz $25,.Lepilogue\n\t"
                     "nop\n\t"
                     "lhu $12,0x2A($8)\n\t"
                     "lui $10,%%hi(mapPacketVertices)\n\t"
                     "addiu $10,$10,%%lo(mapPacketVertices)\n\t"
                     "lw $10,0x0($10)\n\t"
                     "sll $12,$12,3\n\t"
                     "addu $12,$12,$10\n\t"
                     "addu $9,$12,$0\n\t"
                     "lbu $10,0x28($8)\n\t"
                     "lui $13,0x1F80\n\t"
                     "addiu $14,$13,0x0130\n\t"
                     "addiu $15,$14,0x0130\n\t"
                     ".set reorder"
                     : : : "memory", "$9", "$10", "$13", "$14", "$15");
    /* RTPT projects three vertices while the CPU clips the preceding batch. */
    gte_ldv3_contiguous(second);
    ADDI(third, third, -3);
    second += 3 * sizeof(MapVertex);
    gte_rtpt();
    __asm__ volatile(".set noreorder\n\t"
                     "lui $11,%%hi(viewportWidth)\n\t"
                     "addiu $11,$11,%%lo(viewportWidth)\n\t"
                     "lhu $11,0x0($11)\n\t"
                     "blez $10,.Lproject_store_3\n\t"
                     "nop\n\t"
                     ".set reorder"
                     : : : "memory", "$11");
    gte_stsxy3_contiguous(screens);
    gte_stsz3_contiguous(depths);
    __asm__ volatile(".set noreorder\n\t"
                     ".Lproject_next_3:\n\t"
                     ".set reorder"
                     : : : "memory");
    gte_ldv3_contiguous(second);
    ADDI(third, third, -3);
    second += 3 * sizeof(MapVertex);
    gte_rtpt();
    MARK_OUTSIDE_X();
    outside += 3;
    screens += 3 * sizeof(s32);
    depths += 3 * sizeof(s32);
    __asm__ volatile(".set noreorder\n\t"
                     ".Lproject_store_3:\n\t"
                     ".set reorder"
                     : : : "memory");
    gte_stsxy3_contiguous(screens);
    gte_stsz3_contiguous(depths);
    __asm__ volatile(".set noreorder\n\t"
                     "bgtz $10,.Lproject_next_3\n\t"
                     "nop\n\t"
                     ".set reorder"
                     : : : "memory");
    MARK_OUTSIDE_X();

    /* Dispatch one terrain packet. An accepted quad may be subdivided before linking. */
    first = ((const MapTile *)first)->groups[0].packetOffset;
    __asm__ volatile(".set noreorder\n\t"
                     "lui $24,%%hi(mapPacketStream)\n\t"
                     "addiu $24,$24,%%lo(mapPacketStream)\n\t"
                     "lw $24,0x0($24)\n\t"
                     "lui $13,0x1F80\n\t"
                     "addiu $14,$13,0x0130\n\t"
                     "addiu $15,$14,0x0130\n\t"
                     "addu $24,$24,$8\n\t"
                     ".Lface_loop:\n\t"
                     "lbu $8,0x3($24)\n\t"
                     "nop\n\t"
                     "addiu $1,$0,0x3C\n\t"
                     "bne $8,$1,.Lcheck_ft4\n\t"
                     "addiu $31,$0,0x18\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$8", "$13", "$14", "$15", "$24");
    READ_INDICES_4();
    __asm__ volatile(".set noreorder\n\t"
                     "addu $1,$15,$8\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$9\n\t"
                     "beqz $7,.Lgt4_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$10\n\t"
                     "beqz $7,.Lgt4_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$11\n\t"
                     "beqz $7,.Lgt4_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "nop\n\t"
                     "bnez $7,.Lnext_face\n\t"
                     "nop\n\t"
                     ".Lgt4_visible:\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$7");
    SCALE_INDICES_4();
    LOAD_SCREEN_TRIPLE();
    area = (s8)((const GouraudMapQuad *)record)->shading.flags.enabled;
    sample = (u32)((const GouraudMapQuad *)record)->texture;
    gte_nclip();
    __asm__ volatile(".set noreorder\n\t"
                     "beqz $3,.Lnext_face\n\t"
                     "addu $2,$2,$18\n\t"
                     ".set reorder"
                     : : : "memory", "$2");
    WRITE_TEXTURE_PAIR(GouraudTexturedQuad);
    gte_stsxy3_gt(cursor);
    gte_stopz(area);
    address = screens + fourth;
    __asm__ volatile("lwc2 $12,0(%0)" : : "r"(address) : "memory");
    WRITE_QUAD_UVS(GouraudTexturedQuad);
    gte_nclip();
    ACCUMULATE_DEPTH_4();
    gte_stopz(sample);

    /* Gouraud quad. Accept either visible triangle or a double-sided face. */
    __asm__ volatile(".set noreorder\n\t"
                     "blez $8,.Lnext_face\n\t"
                     "lb $1,0xF($24)\n\t"
                     "blez $2,.Lgt4_accepted\n\t"
                     "nop\n\t"
                     "bgtz $3,.Lgt4_accepted\n\t"
                     "nop\n\t"
                     "beqz $1,.Lnext_face\n\t"
                     "nop\n\t"
                     ".Lgt4_accepted:\n\t"
                     ".set reorder"
                     : : : "memory", "$1");
    CLAMP_BUCKET(GOURAUD_DEPTH_BIAS);
    address = (s32)first < SUBDIVISION_DEPTH_LIMIT;
    __asm__ volatile(".set noreorder\n\t"
                     "beqz $1,.Lgt4_emit_direct\n\t"
                     "addiu $8,$5,0x170\n\t"
                     "slt $8,$8,$23\n\t"
                     "beqz $8,.Lgt4_emit_direct\n\t"
                     "nop\n\t"
                     "sw $4,0x20($29)\n\t"
                     "sw $6,0x24($29)\n\t"
                     "sw $25,0x28($29)\n\t"
                     "sw $12,0x2C($29)\n\t"
                     "sw $13,0x30($29)\n\t"
                     "sw $14,0x34($29)\n\t"
                     "sw $15,0x38($29)\n\t"
                     "sw $24,0x3C($29)\n\t"
                     ".set reorder" : : : "memory", "$1", "$8");
    PREPARE_SUBDIVISION();
    __asm__ volatile(".set noreorder\n\t"
                     "jal subdivideGouraudMapQuad\n\t"
                     "addu $5,$12,$0\n\t"
                     "addu $5,$2,$0\n\t"
                     "addiu $31,$0,0x18\n\t"
                     "lw $4,0x20($29)\n\t"
                     "lw $6,0x24($29)\n\t"
                     "lw $25,0x28($29)\n\t"
                     "lw $12,0x2C($29)\n\t"
                     "lw $13,0x30($29)\n\t"
                     "lw $14,0x34($29)\n\t"
                     "lw $15,0x38($29)\n\t"
                     "lw $24,0x3C($29)\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$4", "$5", "$6", "$7", "$8", "$13", "$14", "$15", "$24", "$25");
    CLAMP_PACKET_ROOM();
    __asm__ volatile(".set noreorder\n\t"
                     "j .Lnext_face\n\t"
                     "addiu $22,$22,-1\n\t"
                     ".Lgt4_emit_direct:\n\t"
                     "swc2 $12,0x2C($5)\n\t"
                     ".set reorder"
                     : : : "memory", "$22");
    WRITE_GOURAUD_4(GouraudTexturedQuad);
    __asm__ volatile(".set noreorder\n\t"
                     "addiu $1,$0,0x34\n\t"
                     ".Llink_packet:\n\t"
                     ".set reorder"
                     : : : "memory", "$1");
    /* Link the packet to its bucket. The DMA length excludes the tag word. */
    bucket <<= 2;
    ADD(bucket, bucket, table);
    third = *(u32 *)bucket;
    first = 0xff000000;
    __asm__("not %0,%0" : "+r"(first));
    ADDI(remaining, remaining, -1);
    ADDI(fourth, address, -4);
    fourth <<= 22;
    third &= first;
    fourth |= third;
    *(u32 *)cursor = fourth;
    fourth = cursor & first;
    *(u32 *)bucket = fourth;
    cursor += address;

    /* Advance through face, tile and pass loops, then restore the frame. */

    __asm__ volatile(".Lnext_face:" : "+r"(facesLeft) : : "memory");
    facesLeft--;
    __asm__ volatile(".set noreorder\n\t"
                     "bgtz $25,.Lface_loop\n\t"
                     "addu $24,$24,$31\n\t"
                     ".Lnext_tile:\n\t"
                     "addiu $17,$17,-1\n\t"
                     "bgtz $17,.Ltile_loop\n\t"
                     "addiu $21,$21,2\n\t"
                     ".set reorder" : : : "memory", "$21", "$24", "$25");
    first = pass - LAST_TERRAIN_PASS;
    __asm__ volatile(".set noreorder\n\t"
                     "bltz $8,.Lpass_loop\n\t"
                     "addiu $16,$16,1\n\t"
                     ".Lepilogue:\n\t"
                     "addu $2,$22,$0\n\t"
                     "lw $31,0x40($29)\n\t"
                     "lw $16,0x44($29)\n\t"
                     "lw $17,0x48($29)\n\t"
                     "lw $18,0x4C($29)\n\t"
                     "lw $19,0x50($29)\n\t"
                     "lw $20,0x54($29)\n\t"
                     "lw $21,0x58($29)\n\t"
                     "lw $22,0x5C($29)\n\t"
                     "lw $23,0x60($29)\n\t"
                     "jr $31\n\t"
                     "addiu $29,$29,0x94\n\t"
                     ".Lcheck_ft4:\n\t"
                     "addiu $1,$0,0x2C\n\t"
                     "bne $8,$1,.Lcheck_gt3\n\t"
                     "addiu $31,$0,0x10\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$2", "$8", "$16", "$18", "$19", "$20", "$21", "$22", "$23", "$24", "$25");
    READ_INDICES_4();
    __asm__ volatile(".set noreorder\n\t"
                     "addu $1,$15,$8\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$9\n\t"
                     "beqz $7,.Lft4_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$10\n\t"
                     "beqz $7,.Lft4_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$11\n\t"
                     "beqz $7,.Lft4_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "nop\n\t"
                     "bnez $7,.Lnext_face\n\t"
                     "nop\n\t"
                     ".Lft4_visible:\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$7");
    SCALE_INDICES_4();
    LOAD_SCREEN_TRIPLE();
    area = (s8)((const FlatMapQuad *)record)->enabled;
    sample = (u32)((const FlatMapQuad *)record)->texture;
    gte_nclip();
    __asm__ volatile(".set noreorder\n\t"
                     "beqz $3,.Lnext_face\n\t"
                     "addu $2,$2,$18\n\t"
                     ".set reorder"
                     : : : "memory", "$2");
    WRITE_TEXTURE_PAIR(TexturedQuad);
    gte_stsxy3_ft(cursor);
    gte_stopz(area);
    address = screens + fourth;
    __asm__ volatile("lwc2 $12,0(%0)" : : "r"(address) : "memory");
    WRITE_QUAD_UVS(TexturedQuad);
    gte_nclip();
    ACCUMULATE_DEPTH_4();
    gte_stopz(sample);
    __asm__ volatile(".set noreorder\n\t"
                     "blez $8,.Lnext_face\n\t"
                     "lb $1,0x9($24)\n\t"
                     "blez $2,.Lft4_accepted\n\t"
                     "nop\n\t"
                     "bgtz $3,.Lft4_accepted\n\t"
                     "nop\n\t"
                     "beqz $1,.Lnext_face\n\t"
                     "nop\n\t"
                     ".Lft4_accepted:\n\t"
                     ".set reorder"
                     : : : "memory", "$1");
    CLAMP_BUCKET(FLAT_DEPTH_BIAS);
    address = (s32)first < SUBDIVISION_DEPTH_LIMIT;
    __asm__ volatile(".set noreorder\n\t"
                     "beqz $1,.Lft4_emit_direct\n\t"
                     "addiu $8,$5,0x120\n\t"
                     "slt $8,$8,$23\n\t"
                     "beqz $8,.Lft4_emit_direct\n\t"
                     "nop\n\t"
                     "sw $4,0x20($29)\n\t"
                     "sw $6,0x24($29)\n\t"
                     "sw $25,0x28($29)\n\t"
                     "sw $12,0x2C($29)\n\t"
                     "sw $13,0x30($29)\n\t"
                     "sw $14,0x34($29)\n\t"
                     "sw $15,0x38($29)\n\t"
                     "sw $24,0x3C($29)\n\t"
                     ".set reorder" : : : "memory", "$1", "$8");
    PREPARE_SUBDIVISION();
    __asm__ volatile(".set noreorder\n\t"
                     "jal subdivideFlatMapQuad\n\t"
                     "addu $5,$12,$0\n\t"
                     "addu $5,$2,$0\n\t"
                     "addiu $31,$0,0x10\n\t"
                     "lw $4,0x20($29)\n\t"
                     "lw $6,0x24($29)\n\t"
                     "lw $25,0x28($29)\n\t"
                     "lw $12,0x2C($29)\n\t"
                     "lw $13,0x30($29)\n\t"
                     "lw $14,0x34($29)\n\t"
                     "lw $15,0x38($29)\n\t"
                     "lw $24,0x3C($29)\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$4", "$5", "$6", "$7", "$8", "$13", "$14", "$15", "$24", "$25");
    CLAMP_PACKET_ROOM();
    __asm__ volatile(".set noreorder\n\t"
                     "j .Lnext_face\n\t"
                     "addiu $22,$22,-1\n\t"
                     ".Lft4_emit_direct:\n\t"
                     "swc2 $12,0x20($5)\n\t"
                     ".set reorder"
                     : : : "memory", "$22");
    WRITE_FLAT_COLOR(TexturedQuad);

    /* Gouraud textured triangle. */
    __asm__ volatile(".set noreorder\n\t"
                     "j .Llink_packet\n\t"
                     "addiu $1,$0,0x28\n\t"
                     ".Lcheck_gt3:\n\t"
                     "addiu $1,$0,0x34\n\t"
                     "bne $8,$1,.Lemit_ft3\n\t"
                     "addiu $31,$0,0x18\n\t"
                     ".set reorder"
                     : : : "memory", "$1");
    READ_INDICES_3();
    __asm__ volatile(".set noreorder\n\t"
                     "addu $1,$15,$8\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$9\n\t"
                     "beqz $7,.Lgt3_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$10\n\t"
                     "beqz $7,.Lgt3_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "nop\n\t"
                     "bnez $7,.Lnext_face\n\t"
                     "nop\n\t"
                     ".Lgt3_visible:\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$7");
    SCALE_INDICES_3();
    LOAD_SCREEN_TRIPLE();
    area = (s8)((const GouraudMapQuad *)record)->shading.flags.enabled;
    sample = (u32)((const GouraudMapQuad *)record)->texture;
    gte_nclip();
    __asm__ volatile(".set noreorder\n\t"
                     "beqz $3,.Lnext_face\n\t"
                     "addu $2,$2,$18\n\t"
                     ".set reorder"
                     : : : "memory", "$2");
    WRITE_TEXTURE_PAIR(GouraudTexturedTriangle);
    gte_stsxy3_gt(cursor);
    gte_stopz(area);
    WRITE_TRIANGLE_UV(GouraudTexturedTriangle);
    ACCUMULATE_DEPTH_3();
    __asm__ volatile(".set noreorder\n\t"
                     "blez $8,.Lnext_face\n\t"
                     "lb $1,0xF($24)\n\t"
                     "bgtz $3,.Lgt3_accepted\n\t"
                     "nop\n\t"
                     "beqz $1,.Lnext_face\n\t"
                     "nop\n\t"
                     ".Lgt3_accepted:\n\t"
                     ".set reorder"
                     : : : "memory", "$1");
    CLAMP_BUCKET(GOURAUD_DEPTH_BIAS);
    WRITE_GOURAUD_3(GouraudTexturedTriangle);

    /* Flat textured triangle and fallback for other packet codes. */
    __asm__ volatile(".set noreorder\n\t"
                     "j .Llink_packet\n\t"
                     "addiu $1,$0,0x28\n\t"
                     ".Lemit_ft3:\n\t"
                     "addiu $31,$0,0x10\n\t"
                     ".set reorder"
                     : : : "memory", "$1");
    READ_INDICES_3();
    __asm__ volatile(".set noreorder\n\t"
                     "addu $1,$15,$8\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$9\n\t"
                     "beqz $7,.Lft3_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "addu $1,$15,$10\n\t"
                     "beqz $7,.Lft3_visible\n\t"
                     "lb $7,0x0($1)\n\t"
                     "nop\n\t"
                     "bnez $7,.Lnext_face\n\t"
                     "nop\n\t"
                     ".Lft3_visible:\n\t"
                     ".set reorder"
                     : : : "memory", "$1", "$7");
    SCALE_INDICES_3();
    LOAD_SCREEN_TRIPLE();
    area = (s8)((const FlatMapQuad *)record)->enabled;
    sample = (u32)((const FlatMapQuad *)record)->texture;
    gte_nclip();
    __asm__ volatile(".set noreorder\n\t"
                     "beqz $3,.Lnext_face\n\t"
                     "addu $2,$2,$18\n\t"
                     ".set reorder"
                     : : : "memory", "$2");
    WRITE_TEXTURE_PAIR(TexturedTriangle);
    gte_stsxy3_ft(cursor);
    gte_stopz(area);
    WRITE_TRIANGLE_UV(TexturedTriangle);
    ACCUMULATE_DEPTH_3();
    __asm__ volatile(".set noreorder\n\t"
                     "blez $8,.Lnext_face\n\t"
                     "lb $1,0x9($24)\n\t"
                     "bgtz $3,.Lft3_accepted\n\t"
                     "nop\n\t"
                     "beqz $1,.Lnext_face\n\t"
                     "nop\n\t"
                     ".Lft3_accepted:\n\t"
                     ".set reorder"
                     : : : "memory", "$1");
    CLAMP_BUCKET(FLAT_DEPTH_BIAS);
    WRITE_FLAT_COLOR(TexturedTriangle);
    __asm__ volatile(".set noreorder\n\t"
                     "j .Llink_packet\n\t"
                     "addiu $1,$0,0x20\n\t"
                     ".set reorder\n\t"
                     ".set at\n\t"
                     ".if 0"
                     : : : "memory", "$1");
}
__asm__(".endif");
