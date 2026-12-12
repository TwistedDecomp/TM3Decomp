#include "gte_vector.h"
#include "scaled_position.h"
#include "controller_legend.h"
#include "psyq_matrix.h"
#include "psyq_memory.h"
#include "menu_battle_settings.h"
#include "level_preview.h"
#include "part_matrix.h"
#include "tim_image.h"

extern void ReadGeomOffset(s32 *x, s32 *y);
extern void SetGeomOffset(s32 x, s32 y);
extern void SetLightMatrix(void *matrix);
extern void SetBackColor(s32 r, s32 g, s32 b);
extern void SetColorMatrix(void *matrix);

s16 previewLightX[4] = {0}, previewLightY[4] = {0}, previewLightZ[4] = {0};
TexturePlacement *menuTexturePlacements = 0;
TransformAxis previewLightBlue = {0};
TransformAxis previewLightGreen = {0};
TransformAxis previewLightRed = {0};
PreviewModel *levelPreviewModel = 0;
s16 previewLightScale[4] = {0};

void renderLevelPreviewModel(u8 *buffer, s32 angle) {
    Matrix rotation;
    PartMatrix lights;
    TransformAxis axis;
    TransformVector vector;
    PartMatrix colors, initialColors;
    s32 screenX, screenY;
    u8 *cursor;
    s32 i;
    PreviewModel *model;

    memset(&initialColors, 0, sizeof(initialColors));
    initialColors.rotation[0][0] = previewLightRed.x;
    initialColors.rotation[0][1] = previewLightRed.y;
    initialColors.rotation[0][2] = previewLightRed.z;
    initialColors.rotation[1][0] = previewLightGreen.x;
    initialColors.rotation[1][1] = previewLightGreen.y;
    initialColors.rotation[1][2] = previewLightGreen.z;
    initialColors.rotation[2][0] = previewLightBlue.x;
    initialColors.rotation[2][1] = previewLightBlue.y;
    initialColors.rotation[2][2] = previewLightBlue.z;
    colors = initialColors;

    PushMatrix();
    ReadGeomOffset(&screenX, &screenY);
    SetGeomOffset(160, 120);
    setRotationMatrixY(angle, &rotation);
    rotation.t[0] = 0;
    rotation.t[1] = 0;
    rotation.t[2] = 3000;

    for (i = 0; i < 3; ++i) {
        TransformVector *direction = &vector;
        s32 x = previewLightX[i];
        s32 y = previewLightY[i];
        s32 z = previewLightZ[i];
        direction->x = x;
        direction->y = y;
        direction->z = z;
        gteNormalizeVec32To16(&vector.x, &axis.x);
        gteScaleVec16To32Q12(&vector.x, previewLightScale[i], &axis.x);
        lights.rotation[i][0] = vector.x;
        lights.rotation[i][1] = vector.y;
        lights.rotation[i][2] = vector.z;
    }

    MulMatrix0((Matrix *)&lights, &rotation, (Matrix *)&lights);
    SetLightMatrix(&lights);
    SetBackColor(48, 48, 48);
    SetColorMatrix(&colors);
    SetRotMatrix(&rotation);
    SetTransMatrix(&rotation);

    cursor = ((MenuFrame *)buffer)->previewPackets;
    model = levelPreviewModel;
    drawLevelPreviewMesh(&model->levels[menuBattleSettings.level], model->faces, model->vertices,
                         (u32 *)&((MenuFrame *)buffer)->menuTags[2], &cursor,
                         ((MenuFrame *)buffer)->previewPackets + sizeof(((MenuFrame *)buffer)->previewPackets));
    SetGeomOffset(screenX, screenY);
    PopMatrix();
}
