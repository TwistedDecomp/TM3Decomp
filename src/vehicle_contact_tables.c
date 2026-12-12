#include "common.h"

/* Indices are into the eight corners built by vehicle_bounds_faces.c. */
u8 vehicleContactPairs[28][2] = {
    { 7, 0 }, { 6, 1 }, { 5, 2 }, { 4, 3 },
    { 1, 0 }, { 2, 1 }, { 2, 3 }, { 3, 0 },
    { 6, 7 }, { 5, 6 }, { 5, 4 }, { 4, 7 },
    { 5, 0 }, { 4, 1 }, { 2, 7 }, { 3, 6 },
    { 5, 7 }, { 4, 6 }, { 2, 0 }, { 3, 1 },
    { 6, 0 }, { 1, 7 }, { 5, 3 }, { 2, 4 },
    { 4, 0 }, { 3, 7 }, { 5, 1 }, { 2, 6 },
};

u8 vehicleContactFaceCorners[6][4] = {
    { 6, 5, 2, 1 },
    { 0, 1, 2, 3 },
    { 7, 6, 1, 0 },
    { 7, 4, 3, 0 },
    { 7, 6, 5, 4 },
    { 4, 5, 2, 3 },
};

u8 vehicleBoundsFaceCorners[6][4] = {
    { 0, 7, 6, 1 },
    { 2, 5, 4, 3 },
    { 3, 4, 7, 0 },
    { 1, 6, 5, 2 },
    { 5, 6, 7, 4 },
    { 3, 0, 1, 2 },
};

s32 vehicleWheelModelParts[4] = { 0, 1, 3, 2 };

/* Major axis, signed secondary axis, then four corners of the projected quad. */
const u8 vehicleShadowCorners[3][4][4] = {
    { { 0, 6, 3, 5 }, { 0, 7, 2, 5 }, { 1, 7, 2, 4 }, { 1, 6, 3, 4 } },
    { { 0, 6, 3, 5 }, { 7, 6, 3, 2 }, { 7, 1, 4, 2 }, { 0, 1, 4, 5 } },
    { { 0, 7, 2, 5 }, { 7, 6, 3, 2 }, { 3, 4, 1, 6 }, { 4, 5, 0, 1 } },
};
