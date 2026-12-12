#include "vehicle_box_face.h"

typedef struct {
    s32 axis[3];
} BoxEndpoint;

static const BoxEndpoint kInitialFraction = {{-1, -1, -1}};

s16 intersectVehicleBoxFace(const MapVertex *origin, const s32 direction[3],
                  const MapVertex *minimum, const MapVertex *maximum, s32 hit[3]) {
    BoxEndpoint endpoint = {{direction[0], direction[1], direction[2]}};
    s16 face[3] = {0};
    BoxEndpoint fraction = kInitialFraction;
    s16 axis;
    s16 selected;

    if (origin) {
        endpoint.axis[0] = (u32)endpoint.axis[0] + origin->x;
        endpoint.axis[1] = (u32)endpoint.axis[1] + origin->y;
        endpoint.axis[2] = (u32)endpoint.axis[2] + origin->z;
    }

    for (axis = 0; axis < 3; ++axis) {
        if (direction[axis] == 0)
            continue;
        if (endpoint.axis[axis] < ((const s16 *)minimum)[axis]) {
            hit[axis] = ((const s16 *)minimum)[axis];
            face[axis] = axis + 3;
            fraction.axis[axis] = (s32)(((u32)endpoint.axis[axis] - ((const s16 *)minimum)[axis]) << 18) / direction[axis];
        } else if (endpoint.axis[axis] > ((const s16 *)maximum)[axis]) {
            hit[axis] = ((const s16 *)maximum)[axis];
            face[axis] = axis;
            fraction.axis[axis] = (s32)(((u32)endpoint.axis[axis] - ((const s16 *)maximum)[axis]) << 18) / direction[axis];
        }
    }

    selected = (fraction.axis[1] >= fraction.axis[0]) ? 1 : 0;
    if (fraction.axis[2] >= fraction.axis[selected])
        selected = 2;

    for (axis = 0; axis < 3; ++axis) {
        if (axis != selected) {
            hit[axis] = (u32)endpoint.axis[axis] - ((s32)((u32)fraction.axis[selected] * direction[axis] + 0x20000) >> 18);
        }
    }
    return face[selected];
}
