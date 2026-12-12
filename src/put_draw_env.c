#include "gpu_environment.h"
#include "gpu_driver.h"

extern const char D_80088C30[];
extern u8 *PsyqMemcpy(u8 *, u8 *, s32);

DrawEnvironment *PutDrawEnv(DrawEnvironment *env) {
    GraphicsDisplayState *state = (GraphicsDisplayState *)&D_80080E50.debugLevel;
    DrawPacket *packet;
    GraphicsDriver *driver;

    if (state->debugLevel >= 2) {
        D_80080E4C(D_80088C30, (u32)env);
    }
    packet = &env->packet;
    SetDrawEnv2(packet, env);
    driver = D_80080E48;
    packet->tag.address = 0xFFFFFF;
    driver->enqueue(driver->submit.command, (s32)packet, sizeof(*packet), 0);
    PsyqMemcpy(state->currentEnvironment, (u8 *)env, sizeof(*env));
    return env;
}
