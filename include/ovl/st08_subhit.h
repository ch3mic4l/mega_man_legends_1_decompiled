#ifndef OVL_ST08_SUBHIT_H
#define OVL_ST08_SUBHIT_H

#include "common.h"
#include "ps1ptr.h"

/* st08: the hit block at +0x348 of a stage record (PS1-layout: offsets from 0x348). func_80105B9C takes its address, has
 * Nearobj_append_single fill the hit mask at +8 and clears it after; Stg_react_or_slide_actor tests that mask before passing it on. */
typedef struct {
    u8 pad0[0x8];
    u32 hits;       /* 0x08 (StgRec f350) */
} StgSubHit;
PS1_LAYOUT(StgSubHit, 0xC);

#endif
