#include "battle_state.h"

static inline void writePreset(BattleState *state, s32 player, s32 profile, s32 alternate) {
    BindingProfile *binding = &state->participants[player].settings.bindings[profile];

    switch (profile) {
    case 0:
        binding->reserved0 = 0;
        binding->buttons[BIND_STEER_LEFT] = 0x8000;
        binding->buttons[BIND_STEER_RIGHT] = 0x2000;
        binding->buttons[BIND_BRAKE] = alternate ? 0x80 : 0;
        binding->buttons[BIND_REAR_BRAKE] = alternate ? 0x4000 : 0x40;
        binding->buttons[BIND_THROTTLE] = alternate ? 0x40 : 0x1080;
        binding->buttons[BIND_CHANGE_VIEW] = 0x20;
        binding->buttons[BIND_REVERSE] = alternate ? 0x10 : 0x4000;
        binding->buttons[BIND_NEXT_WEAPON] = 0x8;
        binding->buttons[BIND_PREVIOUS_WEAPON] = 0x4;
        binding->buttons[BIND_MACHINE_GUN] = 0x2;
        binding->buttons[BIND_FIRE_WEAPON] = 1;
        binding->buttons[BIND_TURBO] = alternate ? 0x1000 : 0x10;
        binding->channels[0][0] = 0x80;
        binding->channels[0][1] = 0x10;
        binding->channels[0][2] = 0x74;
        binding->channels[1][0] = 0;
        binding->channels[1][1] = 0;
        binding->channels[1][2] = 0xFF;
        binding->channels[2][0] = 0;
        binding->channels[2][1] = 0;
        binding->channels[2][2] = 0xFF;
        binding->channels[3][0] = 0;
        binding->channels[3][1] = 0;
        binding->channels[3][2] = 0xFF;
        break;
    case 1:
        binding->reserved0 = 0;
        binding->buttons[BIND_STEER_LEFT] = 0x8000;
        binding->buttons[BIND_STEER_RIGHT] = 0x2000;
        binding->buttons[BIND_BRAKE] = 0;
        binding->buttons[BIND_REAR_BRAKE] = 0x4000;
        binding->buttons[BIND_THROTTLE] = 0;
        binding->buttons[BIND_CHANGE_VIEW] = 0;
        binding->buttons[BIND_REVERSE] = 0x10;
        binding->buttons[BIND_NEXT_WEAPON] = 0x20;
        binding->buttons[BIND_PREVIOUS_WEAPON] = 0;
        binding->buttons[BIND_MACHINE_GUN] = 0x8;
        binding->buttons[BIND_FIRE_WEAPON] = 0x4;
        binding->buttons[BIND_TURBO] = 0x1000;
        binding->channels[0][0] = 0x80;
        binding->channels[0][1] = 0x10;
        binding->channels[0][2] = 0x74;
        binding->channels[1][0] = 0x80;
        binding->channels[1][1] = 0x10;
        binding->channels[1][2] = 0x74;
        binding->channels[2][0] = 0x80;
        binding->channels[2][1] = 0x10;
        binding->channels[2][2] = 0x74;
        binding->channels[3][0] = 0x80;
        binding->channels[3][1] = 0x10;
        binding->channels[3][2] = 0x74;
        break;
    case 2:
        binding->reserved0 = 0;
        binding->buttons[BIND_STEER_LEFT] = 0x8000;
        binding->buttons[BIND_STEER_RIGHT] = 0x2000;
        binding->buttons[BIND_BRAKE] = alternate ? 0x80 : 0;
        binding->buttons[BIND_REAR_BRAKE] = alternate ? 0x4000 : 0x40;
        binding->buttons[BIND_THROTTLE] = alternate ? 0x40 : 0x1080;
        binding->buttons[BIND_CHANGE_VIEW] = alternate ? 0x220 : 0x20;
        binding->buttons[BIND_REVERSE] = alternate ? 0x410 : 0x4200;
        binding->buttons[BIND_NEXT_WEAPON] = 0x8;
        binding->buttons[BIND_PREVIOUS_WEAPON] = 0x4;
        binding->buttons[BIND_MACHINE_GUN] = 2;
        binding->buttons[BIND_FIRE_WEAPON] = 1;
        binding->buttons[BIND_TURBO] = alternate ? 0x1000 : 0x410;
        binding->channels[0][0] = 0x80;
        binding->channels[0][1] = 0x20;
        binding->channels[0][2] = 0x74;
        binding->channels[1][0] = 0x80;
        binding->channels[1][1] = 0x20;
        binding->channels[1][2] = 0x74;
        binding->channels[2][0] = 0x80;
        binding->channels[2][1] = 0x20;
        binding->channels[2][2] = 0x74;
        binding->channels[3][0] = 0x80;
        binding->channels[3][1] = 0x20;
        binding->channels[3][2] = 0x74;
        break;
    }
}

void setAlternateControllerBindings(BattleState *state, s32 player, s32 profile) {
    writePreset(state, player, profile, 1);
}

void setDefaultControllerBindings(BattleState *state, s32 player, s32 profile) {
    writePreset(state, player, profile, 0);
}
