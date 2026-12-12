#include "vehicle_health.h"
#include "scaled_position.h"
#include "rounded_multiply.h"
#include "common.h"

void computeVehicleForwardEffectStep(VehicleVitals *vehicle, s16 *step)
{
    s32 vec[3];
    s32 *vector;
    s16 sv[4];
    s16 *ps = sv;
    s32 t;

    vec[0] = (vehicle->contacts[7].velocity[0] + vehicle->contacts[6].velocity[0]) / 2;
    vec[1] = (vehicle->contacts[7].velocity[1] + vehicle->contacts[6].velocity[1]) / 2;
    vec[2] = (vehicle->contacts[7].velocity[2] + vehicle->contacts[6].velocity[2]) / 2;

    {
        s32 x0 = vehicle->transform.m[2];
        s32 x1 = vehicle->transform.m[5];
        s32 x2 = vehicle->transform.m[8];
        sv[0] = x0;
        ps[1] = x1;
        ps[2] = x2;
    }

    t = dotVec32By16(vec, ps);
    gteScaleVec16To32Q12(vec, (t + 0x800) >> 12, ps);

    vector = vec;
    {
        s32 *pv = vector;
        s32 w0, w1, w2;

        w0 = vector[0];
        w1 = pv[1];
        w2 = pv[2];

        sv[0] = w0;
        ps[1] = w1;
        ps[2] = w2;
        step[2] = 0;
        step[1] = 0;
        step[0] = 0;
        gteAddScaledVec16To16Q12(step, 0x88, ps, step);
    }
}
