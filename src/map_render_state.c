#include "map_strip.h"
#include "terrain_geometry.h"

/* The TER loader installs the geometry section after rebasing its arrays. */
TerrainGeometry *terrainGeometry __attribute__((section(".sdata.geometry"))) = 0;

/* drawMapStrip supplies the same packet stream to every subdivision. */
#define STRIP_STATE __attribute__((section(".sdata.strip"), aligned(4)))
u32 *stripOrderingTable STRIP_STATE = 0;
u8 **stripPacketCursor STRIP_STATE = 0;
u8 *stripPacketLimit STRIP_STATE = 0;
const QuadTexture *stripTexture STRIP_STATE = 0;

/* rebaseTileMap locates both arrays. The animator uploads a frame by offset. */
#define ANIMATION_STATE __attribute__((section(".sdata.animation"), aligned(4)))
u32 *textureAnimationOffsets ANIMATION_STATE = 0;
u32 texturePixelBaseAddress ANIMATION_STATE = 0;
