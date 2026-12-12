#include "gpu_environment.h"
#include "gpu_driver.h"

extern const char D_80088C48[];
extern u8 *PsyqMemcpy(u8 *, u8 *, s32);

void DrawOTagEnv(u32 *ot, DrawEnvironment *env) {
    GraphicsDisplayState *state = (GraphicsDisplayState *)&D_80080E50.debugLevel;
    DrawPacket *packet;
    GraphicsDriver *driver;

    if (state->debugLevel >= 2) {
        D_80080E4C(D_80088C48, (u32)ot, (u32)env);
    }
    packet = &env->packet;
    SetDrawEnv2(packet, env);
    driver = D_80080E48;
    env->packet.tag.address = (u32)ot;
    driver->enqueue(driver->submit.command, (s32)packet, sizeof(*packet), 0);
    PsyqMemcpy(state->currentEnvironment, (u8 *)env, sizeof(*env));
}
