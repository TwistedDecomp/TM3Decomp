#ifndef TM3_TERRAIN_GEOMETRY_H
#define TM3_TERRAIN_GEOMETRY_H

#include "tile_map.h"
#include "gpu_tag.h"

typedef struct {
    u8 vertexCount, polygonCount;
    u16 firstVertex;
    u32 polygonByteOffset;
} TerrainModel;

typedef struct {
    MapPolygon polygon;
    union {
        u32 colors[3];
        struct { u8 first[4], secondRgb[3], doubleSided; } flags;
    } shading;
} TerrainPolygon;

typedef struct {
    TerrainModel models[17];
    u32 polygonCount, vertexCount;
    TerrainPolygon *polygons;
    MapVertex *vertices;
    u32 field98;
} TerrainGeometry;

extern TerrainGeometry *terrainGeometry;
void drawTerrainGouraudModel(const TerrainModel *model, const TerrainPolygon *polygons,
                   const MapVertex *vertices, GpuTag *head, u8 **cursor, u8 *limit);

#endif
