#ifndef TM3_VEHICLE_BOX_FACE_H
#define TM3_VEHICLE_BOX_FACE_H

#include "tile_map.h"

enum { VEHICLE_FACE_MAX_Z = 2 };

/* Maximum X/Y/Z faces are 0/1/2, minimum faces 3/4/5. If no plane
 * is crossed, the query returns 0 and preserves the caller's hit[2]. */
s16 intersectVehicleBoxFace(const MapVertex *origin, const s32 direction[3],
                  const MapVertex *minimum, const MapVertex *maximum, s32 hit[3]);

#endif
