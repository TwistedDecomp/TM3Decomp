#ifndef TM3_CONTROLLER_BINDINGS_H
#define TM3_CONTROLLER_BINDINGS_H

#include "common.h"

enum {
    BIND_STEER_LEFT, BIND_STEER_RIGHT, BIND_BRAKE, BIND_REAR_BRAKE,
    BIND_THROTTLE, BIND_REVERSE, BIND_NEXT_WEAPON, BIND_PREVIOUS_WEAPON,
    BIND_MACHINE_GUN, BIND_FIRE_WEAPON, BIND_TURBO, BIND_CHANGE_VIEW, BIND_ACTION_COUNT
};

typedef struct {
    u16 reserved0;
    u16 buttons[BIND_ACTION_COUNT];
    u8 channels[4][3];
} BindingProfile;

struct BattleState;
void setAlternateControllerBindings(struct BattleState *state, s32 player, s32 profile);
void setDefaultControllerBindings(struct BattleState *state, s32 player, s32 profile);

#endif
