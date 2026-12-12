#include "player_view.h"

/* The chase branches index slots 1 through 4. Slots 0 and 5 are never
 * fetched by the in-car and map-marker branches. Each trailing zero may
 * also be alignment after five halfwords in the original declaration. */
s16 cameraHeightOffsets[6] = {92, 160, 200, 270, 640, 0};
s16 cameraFollowDistances[6] = {340, 520, 580, 640, 768, 0};
