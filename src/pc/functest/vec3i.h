/* The game file's own `Vec3i` (src/main/collide_moji_hud.c: three s32) and the production declaration of Map_set_probe_vector, for the tests that call it: the definition takes a
 * `Vec3i *`, so a test declares and calls it with that type (a differently typed declaration is an incompatible function type even where the pointers have one
 * representation); a synthetic vector is cast to `Vec3i *` at the call. */
#ifndef VEC3I_H
#define VEC3I_H

#include "common.h"

typedef struct {
    s32 x, y, z;
} Vec3i;

void Map_set_probe_vector(Vec3i *vec);

#endif
