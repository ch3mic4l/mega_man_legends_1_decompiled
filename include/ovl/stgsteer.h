#ifndef OVL_STGSTEER_H
#define OVL_STGSTEER_H

#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

/* The block at 0x348 of the stage record as the steering handler of a walking object keeps its address in a register (st03 Stg_walker_step, st13
 * Stg_walker_step, st12 Stg_walker_step: the same handler in each overlay). PS1-layout: offsets from 0x348 in the comments, with the StgRec fields they overlay
 * (sub, f350, f354 and the target position at f36C). Reach it with a cast of (u8 *)rec + 0x348 tagged PS1-layout. */
typedef struct {
    u16 flags;      /* 0x00 */
    s16 heading;    /* 0x02 (StgRec sub.f2), the target heading: the turn state 20 steers toward it, Bearing_step_toward_angle(heading, f56, f64) */
    s16 countdown;  /* 0x04, frames left in the current walk/wait: drawn at random (rand() & 0xFF, or 1..32), counted down to 0 */
    u8 pad6[0x2];
    u32 dist;       /* 0x08 (StgRec f350), the distance to the player (Actor_position_distance result, stored each frame; walk speed switches at 300) */
    u32 state_flags;         /* 0x0C (StgRec f354, a flag word) */
    u8 pad10[0xC];
    s16 decel;      /* 0x1C (StgRec f364, the speed damper step): taken from vel_x each frame until the speed is below it, then both cleared */
    u8 pad1E[0x6];
    StgPos target;  /* 0x24 (StgRec f36C) */
} StgSteerSub;
PS1_LAYOUT(StgSteerSub, 0x2C);

#endif
