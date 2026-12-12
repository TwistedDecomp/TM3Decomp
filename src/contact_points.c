#include "psyq_matrix.h"
#include "vehicle_health.h"

extern s32 RotTransSV(void *in, void *out, s32 *flags);

void transformContactPoints(VehicleVitals *vehicle) {
    s32 i, entryOffset, vertexOffset, flags;
    u8 *cursor;
    u8 *entity = (u8 *)vehicle;
    const u32 transformedOffset = (u32)&((VehicleVitals *)0)->contacts[0].transformed;

    SetRotMatrix(&vehicle->transform);
    SetTransMatrix(&vehicle->transform);
    i = 0;
    cursor = entity;
    entryOffset = (u32)&((VehicleVitals *)0)->contacts;
    vertexOffset = (u32)&((VehicleVitals *)0)->scaledBounds.corners;
    do {
        ContactPoint *point = (ContactPoint *)(entity + entryOffset);
        ModelVertex *transformed = (ModelVertex *)(cursor + transformedOffset);
        s32 *fixed;
        s32 x, y, z;
        RotTransSV(entity + vertexOffset, &point->transformed, &flags);
        x = transformed->x;
        y = transformed->y;
        z = transformed->z;
        fixed = point->fixed;
        fixed[0] = x * 4096;
        fixed[1] = y * 4096;
        fixed[2] = z * 4096;
        cursor += sizeof(*point);
        entryOffset += sizeof(*point);
        vertexOffset += sizeof(ModelVertex);
        i++;
    } while (i < 8);
}
