#ifndef OVL_ST1B_ROUTE_H
#define OVL_ST1B_ROUTE_H
#include "common.h"
#include "ps1ptr.h"

/* The route block at 0xCC of the walker record (PS1-layout; offsets from 0xCC). */
typedef struct {
    u8 pad0[0x18];
    s16 heading; /* 0x18 (StgRec +0xE4) */
    s16 turn_angle;     /* 0x1A */
    s16 half_turn_angle;     /* 0x1C */
    u8 pad1E[0x2];
    u8 point;    /* 0x20, index into St1b_route_points (8 B each) */
    u8 pad21;
    u8 link_bits; /* 0x22 (StgRec +0xEE), bit i set while linked object i (the addresses at 0x00..0x0C) is alive: Stg_route_actor_init sets 0xF,
                   * Stg_route_actor_check_links clears a bit when its object's byte 2 is no longer 0x33, Stg_route_point_event tests bits 1/2/4/8 */
    u8 pad23;
} St1bRoute;
PS1_LAYOUT(St1bRoute, 0x24);
#endif
