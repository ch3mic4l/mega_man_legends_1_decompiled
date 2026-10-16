#ifndef OVL_STGSTEER_H
#define OVL_STGSTEER_H

#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"

/* The block at 0x348 of the stage record as the steering handler of a walking object keeps its address in a register (st03 func_8010EC54, st13
 * func_80110A10, st12 func_80105994: the same handler in each overlay). PS1-layout: offsets from 0x348 in the comments, with the StgRec fields they overlay
 * (sub, f350, f354 and the target position at f36C). Reach it with a cast of (u8 *)rec + 0x348 tagged PS1-layout. */
typedef struct {
    u16 flags;      /* 0x00 */
    s16 f2;         /* 0x02 (StgRec sub.f2), the target heading */
    s16 f4;         /* 0x04, a countdown */
    u8 pad6[0x2];
    u32 f8;         /* 0x08 (StgRec f350, a distance) */
    u32 fC;         /* 0x0C (StgRec f354, a flag word) */
    u8 pad10[0x14];
    StgPos target;  /* 0x24 (StgRec f36C) */
} StgSteerSub;
PS1_LAYOUT(StgSteerSub, 0x2C);

#endif
