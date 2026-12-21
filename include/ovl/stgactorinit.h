#ifndef OVL_STGACTORINIT_H
#define OVL_STGACTORINIT_H

#include "ovl/stgrec.h"

/* A halfword and two bytes on a word boundary: the hit lanes at 0x368 (f368, f36A, f36B; Stg_take_hit_stun_threshold reads them as one
 * word) and the heading lanes at 0x36C (f36C, f36E, f36F). Stg_actor_init clears each as one four-byte record (PS1-layout). */
typedef struct {
    u16 half;
    u8 byte2;
    u8 byte3;
} __attribute__((aligned(4))) StgHitLanes;
PS1_LAYOUT(StgHitLanes, 4);

/* Stg_actor_init's view of the actor record up to 0x370 (PS1-layout): the chase result word at 0x358 (StgChase348.hit, Stg_actor_update),
 * the ground flag word at 0x35C (Stg_ground_check_flags) and the two lane records. */
typedef struct {
    STG_REC_HEAD
    STG_REC_350_GENERIC
    u8 pad354[4];
    s32 chase_result;
    u32 ground_flags;
    u8 pad360[8];
    StgHitLanes hit;
    StgHitLanes heading;
} StgActorInitView;
PS1_LAYOUT(StgActorInitView, 0x370);
STATIC_ASSERT(STG_OFF(StgActorInitView, chase_result) == 0x358, stg_actor_init_chase);
STATIC_ASSERT(STG_OFF(StgActorInitView, ground_flags) == 0x35C, stg_actor_init_ground);
STATIC_ASSERT(STG_OFF(StgActorInitView, hit) == 0x368, stg_actor_init_hit);
STATIC_ASSERT(STG_OFF(StgActorInitView, heading) == 0x36C, stg_actor_init_heading);

#endif
