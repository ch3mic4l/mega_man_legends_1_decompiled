#ifndef PC_INTERP_KEYS_H
#define PC_INTERP_KEYS_H

#include "resolve.h"

typedef enum {
    PC_KEY_PLAYER = 1, PC_KEY_AIR, PC_KEY_JOINT, PC_KEY_PLACED, PC_KEY_UNFLAGGED
} PcInterpSite;

typedef struct {
    const void *object;
    uint64_t generation;
    unsigned site, kind, part, model, mesh, draw;
} PcInterpKey;

typedef struct {
    uint64_t draws, keyed, unknown_owner, unsupported, full, no_previous;
} PcInterpKeyCounts;

/* Enable before boot. Late installation deliberately misses unknown owners
 * until their next allocation. Call cut for a discontinuity detected by N1. */
void pc_interp_keys_enable(bool enable);
void pc_keys_cut(void);
PcInterpKeyCounts pc_interp_key_counts(void);
/* Copy the key at transform load. NULL outside the mesh or on a miss.
 * Previous values live until the next frame boundary or cut. */
const PcInterpKey *pc_interp_key_current(void);
const PcInterpTransform *pc_interp_key_previous(const PcInterpKey *key, PcInterpPoint *origin);
const PcInterpPoint *pc_interp_key_origin(void);

#endif
