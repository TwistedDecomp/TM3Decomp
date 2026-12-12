#ifndef MODEL_PARTS_H
#define MODEL_PARTS_H

#include "transform_basis.h"

typedef struct {
    s16 x, y, z;
} ModelPoint;

typedef TransformAxis ModelVertex;

typedef struct {
    s16 firstFace, faceCount, firstVertex, vertexCount;
} ModelGeometryRange;

enum { MODEL_GEOMETRY, DAMAGED_GEOMETRY, MODEL_GEOMETRY_COUNT };

typedef struct {
    ModelGeometryRange geometry[MODEL_GEOMETRY_COUNT];
    ModelPoint position;
    u8 usePartPosition;
    s8 kind;
} ModelPart;

typedef struct {
    s32 count;
    s32 faceCount;
    s32 vertexCount;
    ModelVertex weaponMounts[3];
    ModelPart parts[0];
} PartList;

typedef struct {
    u8 color[3], command;
    u32 uv0Clut, uv1Page;
    s16 uv2, uv3;
    u8 vertices[4];
} ModelFace;

enum { CAR_DETAIL_HIGH, CAR_DETAIL_MEDIUM, CAR_DETAIL_LOW, CAR_DETAIL_COUNT };

typedef struct {
    s32 partListOffset, partOrderOffset;
} CarModelSection;

typedef struct {
    PartList *lists[CAR_DETAIL_COUNT];
    ModelFace *faces[CAR_DETAIL_COUNT];
    ModelVertex *vertices[CAR_DETAIL_COUNT];
    u8 *partOrders[CAR_DETAIL_COUNT];
} PartModel;

s32 computeModelPartRadius(const ModelPart *part, const ModelVertex *modelVertices);
void measureVehicleWheelPart(PartModel *model, s32 kind, s16 *radius, s16 *width);
ModelPart *findVehicleModelPart(PartModel *model, s32 detail, s32 kind);

#endif
