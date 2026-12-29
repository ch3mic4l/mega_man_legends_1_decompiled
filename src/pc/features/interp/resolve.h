#ifndef PC_INTERP_RESOLVE_H
#define PC_INTERP_RESOLVE_H

#include "eligible.h"

typedef struct {
    int16_t r[3][3]; /* signed 4.12, row major */
    int32_t tr[3];
} PcInterpTransform;

typedef struct {
    PcInterpTransform view;
    uint8_t shift, mode;
    uint16_t h;
    int32_t offset[2]; /* signed 16.16 OFX, OFY */
} PcInterpCamera;

typedef struct {
    double x, y;
    uint32_t screen;
} PcInterpScreen;

typedef struct {
    double view[3]; /* signed MAC44 / 4096 */
    PcInterpScreen newest;
    int16_t model[3];
    PcInterpTransform current;
    bool keyed;
    /* Lookup by key. Pass NULL on a miss and pc_interp_object's verdict
     * (including generation and teleport checks) on a hit. */
    const PcInterpTransform *previous;
    PcInterpReason object;
    int carried[3];     /* without a key: how far the world point went since the pass before, in world units; 0: it stood */
} PcInterpVertex;

typedef enum {
    PC_INTERP_KEY = 1, PC_INTERP_WORLD, PC_INTERP_NONE
} PcInterpRule;

typedef enum {
    PC_RESOLVED, PC_REJECTED, PC_NO_RECORD, PC_MODE_CHANGE,
    PC_SINGULAR, PC_OUT_OF_RANGE
} PcResolveReason;

typedef struct {
    double previous[3];
    PcInterpRule rule;
    PcResolveReason why;
    PcInterpReason verdict;
    PcInterpScreen from, to;
    double depth_from, depth_to; /* common units for perspective blend */
} PcInterpMotion;

/* A missing projection still has a newest screen point. Supply it in v
 * with recorded=false. Old camera may be NULL on the first pass. */
PcInterpMotion pc_interp_resolve(const PcInterpVertex *v, bool recorded,
                                 const PcInterpCamera *old, const PcInterpCamera *now,
                                 PcInterpReason pass);
/* The depth a corner is drawn at, for the blend: the GTE's division stops at H/2, so a nearer corner, or one behind the
 * camera, stands on the screen as if it were there. In units both passes share. */
double pc_interp_depth(double z, uint16_t h, unsigned shift);
PcInterpScreen pc_interp_blend(const PcInterpMotion *motion, double t);

#endif
