#ifndef DISTBYTE_H
#define DISTBYTE_H

#include "common.h"

/* Sets the byte D_800A395F from the distance of the position halfwords (x, y, z) at pos to the point at scratchpad 0x28 (src/main/game_80037534.c; the byte's
 * meaning is not read yet). The one declaration the definition and every caller share. */
void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);

#endif
