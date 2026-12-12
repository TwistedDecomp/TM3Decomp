#ifndef TM3_LEVEL_PREVIEW_H
#define TM3_LEVEL_PREVIEW_H

#include "common.h"
#include "transform_basis.h"

/* MENU.DAT starts with fifteen file-relative offsets. */
typedef struct {
    s32 modelOffset;
    s32 characterImageOffsets[14];
} MenuPreviewOffsets;

typedef struct {
    u8 vertexCount;
    u8 faceCount;
    u16 firstVertex;
    s32 faceOffset;
} PreviewLevel;

typedef struct {
    u8 red, green, blue, kind;
    u8 indices[4];
    u8 color1[4], color2[3], doubleSided, color3[4];
} PreviewFace;

typedef struct {
    s32 levelCount;
    s32 faceCount;
    u32 vertexCount;
    PreviewFace *faces;
    TransformAxis *vertices;
    u32 endOffset;
    PreviewLevel *levels;
} PreviewModel;

extern PreviewModel *levelPreviewModel;
extern s16 previewLightX[4], previewLightY[4], previewLightZ[4], previewLightScale[4];
extern TransformAxis previewLightRed, previewLightGreen, previewLightBlue;
void renderLevelPreviewModel(u8 *buffer, s32 angle);
s32 drawLevelPreviewMesh(PreviewLevel *level, PreviewFace *faceBase, TransformAxis *vertexBase,
                  u32 *orderingTable, u8 **cursor, u8 *end);

#endif
