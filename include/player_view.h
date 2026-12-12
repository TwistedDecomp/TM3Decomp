#ifndef TM3_PLAYER_VIEW_H
#define TM3_PLAYER_VIEW_H

#include "input_slot.h"
#include "entity_spawn.h"
#include "transform_basis.h"

typedef struct {
    TransformAxis right, up, forward;
    u8 reserved18[12];
    TransformVector previous, position;
    Matrix view;
    s32 viewOffset, viewChanged;
    u32 viewMode;
    struct BattleVehicle *selectedEntity;
} PlayerView;

enum {
    CAMERA_IN_CAR, CAMERA_CLOSE, CAMERA_MEDIUM, CAMERA_FAR,
    CAMERA_HIGH_CHASE, CAMERA_MAP_MARKER
};
#define cameraHeightOffsets D_8007E99C
#define cameraFollowDistances D_8007E9A8
extern s16 cameraHeightOffsets[6], cameraFollowDistances[6];

enum { PLAYER_VIEW_COUNT = 5 };
extern PlayerView playerViews[PLAYER_VIEW_COUNT];

void setPlayerViewDirection(PlayerView *view, TransformVector *origin, TransformVector *direction);
void aimPlayerViewAt(PlayerView *view, TransformVector *origin, TransformVector *target);

void updateVehicleCameraBasis(PlayerView *camera, struct BattleVehicle *vehicle, s32 reverse);
void buildPlayerViewMatrix(PlayerView *camera);

void updatePlayerCamera(PlayerView *camera, InputSlot *input);

#endif
