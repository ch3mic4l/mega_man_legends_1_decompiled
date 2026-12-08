#ifndef OVL_ST1B_ROUTE_H
#define OVL_ST1B_ROUTE_H
#include "common.h"
#include "ps1ptr.h"

/* The route block at 0xCC of the walker record (PS1-layout; offsets from 0xCC). */
typedef struct {
    u8 pad0[0x18];
    s16 heading; /* 0x18 (StgRec +0xE4) */
    s16 f1A;     /* 0x1A */
    s16 f1C;     /* 0x1C */
    u8 pad1E[0x2];
    u8 point;    /* 0x20, index into St1b_route_points (8 B each) */
} St1bRoute;
PS1_LAYOUT(St1bRoute, 0x22);
#endif
